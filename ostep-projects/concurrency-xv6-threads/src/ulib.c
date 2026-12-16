#include "types.h"
#include "stat.h"
#include "fcntl.h"
#include "user.h"
#include "x86.h"

char*
strcpy(char *s, const char *t)
{
  char *os;

  os = s;
  while((*s++ = *t++) != 0)
    ;
  return os;
}

int
strcmp(const char *p, const char *q)
{
  while(*p && *p == *q)
    p++, q++;
  return (uchar)*p - (uchar)*q;
}

uint
strlen(const char *s)
{
  int n;

  for(n = 0; s[n]; n++)
    ;
  return n;
}

void*
memset(void *dst, int c, uint n)
{
  stosb(dst, c, n);
  return dst;
}

char*
strchr(const char *s, char c)
{
  for(; *s; s++)
    if(*s == c)
      return (char*)s;
  return 0;
}

char*
gets(char *buf, int max)
{
  int i, cc;
  char c;

  for(i=0; i+1 < max; ){
    cc = read(0, &c, 1);
    if(cc < 1)
      break;
    buf[i++] = c;
    if(c == '\n' || c == '\r')
      break;
  }
  buf[i] = '\0';
  return buf;
}

int
stat(const char *n, struct stat *st)
{
  int fd;
  int r;

  fd = open(n, O_RDONLY);
  if(fd < 0)
    return -1;
  r = fstat(fd, st);
  close(fd);
  return r;
}

int
atoi(const char *s)
{
  int n;

  n = 0;
  while('0' <= *s && *s <= '9')
    n = n*10 + *s++ - '0';
  return n;
}

void*
memmove(void *vdst, const void *vsrc, int n)
{
  char *dst;
  const char *src;

  dst = vdst;
  src = vsrc;
  while(n-- > 0)
    *dst++ = *src++;
  return vdst;
}

// ---------------- Thread library ----------------

#define TPGSIZE 4096

// Atomically: old = *addr; *addr += val; return old;   (x86 xaddl)
static inline uint
fetch_and_add(volatile uint *addr, uint val)
{
  asm volatile("lock; xaddl %0, %1"
               : "+r" (val), "+m" (*addr)
               :
               : "memory");
  return val;
}

void
lock_init(lock_t *lk)
{
  lk->ticket = 0;
  lk->turn = 0;
}

// Ticket lock: take a ticket, spin until it is our turn.
void
lock_acquire(lock_t *lk)
{
  uint myturn = fetch_and_add(&lk->ticket, 1);
  while(lk->turn != myturn)
    ;
}

void
lock_release(lock_t *lk)
{
  fetch_and_add(&lk->turn, 1);
}

// clone() needs a page-aligned one-page stack, but malloc() does not
// return page-aligned memory. So we allocate a bit more than two pages,
// round up to a page boundary, and store the original malloc pointer in
// the word just below the aligned stack so thread_join() can free it.
int
thread_create(void (*start_routine)(void*, void*), void *arg1, void *arg2)
{
  void *mem, *stack;
  int pid;

  mem = malloc(2*TPGSIZE + sizeof(void*));
  if(mem == 0)
    return -1;
  stack = (void*)(((uint)mem + sizeof(void*) + TPGSIZE - 1) & ~(TPGSIZE - 1));
  ((void**)stack)[-1] = mem;

  pid = clone(start_routine, arg1, arg2, stack);
  if(pid < 0)
    free(mem);
  return pid;
}

int
thread_join(void)
{
  void *stack;
  int pid;

  pid = join(&stack);
  if(pid < 0)
    return -1;
  free(((void**)stack)[-1]);
  return pid;
}
