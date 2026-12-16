// vmtest: demonstrates the virtual memory changes
//   1. page 0 is unmapped -> null pointer dereference traps
//   2. mprotect()/munprotect() make pages read-only / read-write
//   3. protections are inherited by fork()
//   4. bad arguments return -1
//
// A process that makes an illegal access is killed by the kernel, so every
// "this must crash" case runs in a child process. The child writes into a
// pipe AFTER the illegal access; if the parent reads nothing, the child was
// killed before reaching that line -> the access trapped as expected.
//
// Run inside xv6:   $ vmtest

#include "types.h"
#include "stat.h"
#include "user.h"

#define PGSIZE 4096

int passed = 0, failed = 0;

void
check(int ok, char *name)
{
  if(ok){
    printf(1, "  [PASS] %s\n", name);
    passed++;
  } else {
    printf(1, "  [FAIL] %s\n", name);
    failed++;
  }
}

// What kind of illegal access the child should try.
enum { READ_NULL, WRITE_NULL, WRITE_ADDR, PROTECT_AND_WRITE };

// Run one access in a child process.
// Returns 1 if the child survived the access, 0 if it was killed.
int
survives(int kind, char *addr)
{
  int fd[2], pid, n;
  char c;
  volatile int *np;

  pipe(fd);
  pid = fork();
  if(pid == 0){
    close(fd[0]);
    np = (volatile int*)atoi("0");      // a null pointer the compiler can't see
    if(kind == READ_NULL){
      int x = *np;
      printf(1, "  (child read *NULL = %x)\n", x);
    } else if(kind == WRITE_NULL){
      *np = 1;
    } else if(kind == WRITE_ADDR){
      *(volatile char*)addr = *(volatile char*)addr;   // write the same byte back
    } else if(kind == PROTECT_AND_WRITE){
      if(mprotect(addr, 1) < 0){
        write(fd[1], "F", 1);           // mprotect failed: count as "survived" (test fails)
        exit();
      }
      *(volatile char*)addr = *(volatile char*)addr;
    }
    write(fd[1], "S", 1);               // only reached if no trap happened
    exit();
  }
  close(fd[1]);
  n = read(fd[0], &c, 1);
  close(fd[0]);
  wait();
  return n == 1;
}

// Get `npages` fresh, page-aligned heap pages.
char*
getpages(int npages)
{
  uint cur = (uint)sbrk(0);
  uint pad = (PGSIZE - cur % PGSIZE) % PGSIZE;
  char *p = sbrk(pad + npages*PGSIZE);
  return p + pad;
}

int
main(int argc, char *argv[])
{
  char *page, *code;

  printf(1, "vmtest: starting (\"trap 14\" lines from the kernel are expected)\n");

  // ---------------- 1. Null pointer ----------------
  printf(1, "Test 1: null pointer dereference\n");
  check(!survives(READ_NULL, 0),  "reading *NULL kills the process");
  check(!survives(WRITE_NULL, 0), "writing *NULL kills the process");
  check(write(1, (char*)0, 10) == -1,
        "write(fd, NULL, n): kernel rejects the null pointer (returns -1)");
  check((uint)main >= PGSIZE, "program code starts at 0x1000, not 0");

  // ---------------- 2. mprotect on heap pages ----------------
  printf(1, "Test 2: mprotect / munprotect on a heap page\n");
  page = getpages(3);
  page[0] = 'A';
  page[PGSIZE] = 'B';
  check(survives(WRITE_ADDR, page), "before mprotect: page is writable");
  check(mprotect(page, 1) == 0, "mprotect(page, 1) returns 0");
  check(page[0] == 'A', "after mprotect: page is still readable");
  check(!survives(WRITE_ADDR, page),
        "after mprotect: writing the page kills the process "
        "(child was forked -> protection inherited by fork)");
  check(survives(WRITE_ADDR, page + PGSIZE), "the next page is still writable");
  check(munprotect(page, 1) == 0, "munprotect(page, 1) returns 0");
  page[0] = 'C';                       // the parent itself writes now
  check(page[0] == 'C', "after munprotect: parent can write again");
  check(survives(WRITE_ADDR, page), "after munprotect: child can write again");

  // ---------------- 3. more than one page ----------------
  printf(1, "Test 3: mprotect of several pages\n");
  check(mprotect(page, 3) == 0, "mprotect(page, 3) returns 0");
  check(!survives(WRITE_ADDR, page + 2*PGSIZE), "write to 3rd page kills the process");
  check(munprotect(page, 3) == 0, "munprotect(page, 3) returns 0");
  check(survives(WRITE_ADDR, page + 2*PGSIZE), "3rd page writable again");

  // ---------------- 4. read-only code ----------------
  printf(1, "Test 4: protecting program code\n");
  code = (char*)((uint)main & ~(PGSIZE - 1));
  check(survives(WRITE_ADDR, (char*)main),
        "plain xv6 lets a program overwrite its own code");
  check(!survives(PROTECT_AND_WRITE, code),
        "after mprotect on the code page, overwriting code kills the process");

  // ---------------- 5. bad arguments ----------------
  printf(1, "Test 5: invalid arguments return -1\n");
  check(mprotect(page + 1, 1) == -1,   "addr not page aligned");
  check(mprotect(page, 0) == -1,       "len == 0");
  check(mprotect(page, -1) == -1,      "len < 0");
  check(mprotect((char*)(((uint)sbrk(0) + PGSIZE - 1) & ~(PGSIZE - 1)), 1) == -1,
        "addr past the end of the address space");
  check(mprotect(page, 1000) == -1,    "range goes past the end of the address space");
  check(mprotect(0, 1) == -1,          "addr 0 (page 0 is not mapped)");
  check(munprotect(page + 1, 1) == -1, "munprotect: addr not page aligned");
  check(munprotect(page, 0) == -1,     "munprotect: len == 0");
  page[0] = 'D';
  check(page[0] == 'D', "failed calls changed nothing (page still writable)");

  printf(1, "vmtest: %d passed, %d failed\n", passed, failed);
  if(failed == 0)
    printf(1, "ALL TESTS PASSED\n");
  exit();
}
