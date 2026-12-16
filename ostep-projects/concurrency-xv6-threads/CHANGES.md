# Task 3 – Kernel Threads (xv6)

Base: MIT xv6-public. Build & run: `cd src && make qemu-nox`, then in xv6: `threadtest`.

## Part I – Implementation
| File | Change |
|------|--------|
| `proc.h` | `struct proc` gets `void *ustack` (thread's user stack). |
| `proc.c` | `clone()`: like `fork()` but shares `pgdir`; builds user stack `[0xffffffff][arg1][arg2]`, sets `eip=fcn`, `esp`. |
| `proc.c` | `join()`: waits for a child that shares the address space, returns its pid and stack; does **not** free `pgdir`. |
| `proc.c` | `wait()`: skips threads; frees `pgdir` only if no other process still uses it (`pgdirshared`). |
| `proc.c` | `growproc()`: runs under `ptable.lock` and updates `sz` of **all** threads sharing the address space (malloc/sbrk in threads). |
| `exec.c` | old address space freed only if no other thread uses it (`freepgdirifunused`). |
| `syscall.h/.c`, `usys.S`, `sysproc.c`, `defs.h` | new system calls `clone` (22), `join` (23). |
| `user.h`, `ulib.c` | thread library: `thread_create`, `thread_join`, `lock_t`, `lock_init/acquire/release` (ticket lock with x86 `lock xaddl`). |
| `Makefile` | adds `_threadtest`; links `umalloc.o` into `_forktest` (ulib now uses malloc); `-Wno-array-bounds -Wno-infinite-recursion` so xv6 builds with new gcc. |

## Part II – Demonstration (`threadtest.c`)
1. Arguments reach the thread, globals are shared, `thread_join` returns the right pid.
2. 2 threads increment a shared counter with the ticket lock -> exact result.
3. Same without lock -> lost updates (shows the race the lock prevents).
4. `wait()` returns -1 for threads, `thread_join()` reaps them.
5. `thread_join()` with no threads returns -1.
6. A thread calls `sbrk()`; the main thread sees the memory and the new size.
7. `clone()` rejects an unaligned stack.
8. 8 threads created and joined.
9. `fork()`/`wait()` still work.
