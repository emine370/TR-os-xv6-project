// threadtest: demonstrates that kernel threads (clone/join) and the
// thread library (thread_create/thread_join, ticket lock) work correctly.
//
// Run inside xv6:   $ threadtest

#include "types.h"
#include "stat.h"
#include "user.h"

#define PGSIZE   4096
#define NTHREADS 2   // = number of CPUs in "make qemu" (CPUS := 2)
#define LOOPS    100000   // increments per thread, no lock
#define LLOOPS   10000    // increments per thread, with lock (spinning is slow under QEMU)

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

// ---------- Test 1: arguments reach the thread ----------
volatile int sum_result = 0;

void
add_worker(void *a, void *b)
{
  sum_result = *(int*)a + *(int*)b;   // writes a global -> shared memory
  exit();                             // threads must exit(), not return
}

// ---------- Test 2/3: shared counter, with and without lock ----------
lock_t lock;
volatile int counter = 0;

// counter++ split into read / small delay / write, so a thread switch in
// the middle is likely. Without a lock, updates get lost.
void
increment(void)
{
  volatile int j;
  int tmp = counter;
  for(j = 0; j < 20; j++)
    ;
  counter = tmp + 1;
}

void
locked_worker(void *a, void *b)
{
  int i;
  for(i = 0; i < LLOOPS; i++){
    lock_acquire(&lock);
    increment();
    lock_release(&lock);
  }
  exit();
}

void
unlocked_worker(void *a, void *b)
{
  int i;
  for(i = 0; i < LOOPS; i++)
    increment();        // no lock: race condition on purpose
  exit();
}

// ---------- Test 4: wait() must not reap threads ----------
void
sleepy_worker(void *a, void *b)
{
  sleep(20);
  exit();
}

// ---------- Test 6: a thread grows the shared address space ----------
char * volatile grown = 0;

void
sbrk_worker(void *a, void *b)
{
  char *p = sbrk(2*PGSIZE);
  p[0] = 'O';
  p[2*PGSIZE - 1] = 'K';
  grown = p;
  exit();
}

// ---------- Test 8: many threads, each gets its own index ----------
volatile int seen[8];

void
index_worker(void *a, void *b)
{
  seen[(int)a] = 1;
  exit();
}

int
main(int argc, char *argv[])
{
  int i, pid, pids[8], ok;
  int x = 30, y = 12;

  printf(1, "threadtest: starting\n");

  // 1. Basic create/join, argument passing, shared globals.
  printf(1, "Test 1: thread_create passes arg1/arg2, shares memory\n");
  pid = thread_create(add_worker, &x, &y);
  check(pid > 0, "thread_create returned a pid");
  check(thread_join() == pid, "thread_join returned the same pid");
  check(sum_result == 42, "thread computed 30 + 12 = 42 into shared global");

  // 2. Ticket lock protects a shared counter.
  printf(1, "Test 2: %d threads x %d increments WITH lock\n", NTHREADS, LLOOPS);
  lock_init(&lock);
  counter = 0;
  for(i = 0; i < NTHREADS; i++)
    thread_create(locked_worker, 0, 0);
  for(i = 0; i < NTHREADS; i++)
    thread_join();
  printf(1, "  counter = %d (expected %d)\n", counter, NTHREADS*LLOOPS);
  check(counter == NTHREADS*LLOOPS, "lock prevents lost updates");

  // 3. Same thing without the lock (for comparison, not a pass/fail).
  printf(1, "Test 3: %d threads x %d increments WITHOUT lock (shows why the lock is needed)\n", NTHREADS, LOOPS);
  counter = 0;
  for(i = 0; i < NTHREADS; i++)
    thread_create(unlocked_worker, 0, 0);
  for(i = 0; i < NTHREADS; i++)
    thread_join();
  printf(1, "  counter = %d (expected %d) -> %s\n", counter, NTHREADS*LOOPS,
         counter == NTHREADS*LOOPS ? "no race this time" : "updates were lost");

  // 4. wait() only waits for child processes, join() for threads.
  printf(1, "Test 4: wait() ignores threads, join() reaps them\n");
  pid = thread_create(sleepy_worker, 0, 0);
  check(wait() == -1, "wait() returns -1 (a thread is not a child process)");
  check(thread_join() == pid, "thread_join() reaps the thread");

  // 5. join() with no threads.
  printf(1, "Test 5: join with no threads\n");
  check(thread_join() == -1, "thread_join() returns -1 when there are no threads");

  // 6. Address space growth inside a thread is visible to everyone.
  printf(1, "Test 6: thread calls sbrk(), main thread sees the new memory\n");
  pid = thread_create(sbrk_worker, 0, 0);
  thread_join();
  check(grown != 0 && grown[0] == 'O' && grown[2*PGSIZE - 1] == 'K',
        "main thread reads memory allocated by the thread");
  check((uint)sbrk(0) == (uint)grown + 2*PGSIZE,
        "process size (sz) was updated for all threads");

  // 7. clone() rejects a stack that is not page-aligned.
  printf(1, "Test 7: clone() argument checks\n");
  {
    char *mem = malloc(3*PGSIZE);
    char *aligned = (char*)(((uint)mem + PGSIZE - 1) & ~(PGSIZE - 1));
    check(clone(add_worker, &x, &y, aligned + 4) == -1,
          "clone() with unaligned stack returns -1");
    free(mem);
  }

  // 8. Many threads at once.
  printf(1, "Test 8: 8 threads, each with its own index\n");
  for(i = 0; i < 8; i++)
    pids[i] = thread_create(index_worker, (void*)i, 0);
  ok = 1;
  for(i = 0; i < 8; i++)
    if(pids[i] <= 0) ok = 0;
  for(i = 0; i < 8; i++)
    if(thread_join() <= 0) ok = 0;
  for(i = 0; i < 8; i++)
    if(!seen[i]) ok = 0;
  check(ok, "all 8 threads ran and were joined");

  // 9. A normal fork() still works next to threads.
  printf(1, "Test 9: fork() + wait() still work\n");
  pid = fork();
  if(pid == 0)
    exit();
  check(pid > 0 && wait() == pid, "wait() reaps a forked child process");

  printf(1, "threadtest: %d passed, %d failed\n", passed, failed);
  if(failed == 0)
    printf(1, "ALL TESTS PASSED\n");
  exit();
}
