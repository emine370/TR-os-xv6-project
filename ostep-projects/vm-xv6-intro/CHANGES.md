# Task 4 – Intro to xv6 Virtual Memory

Base: MIT xv6-public. Build & run: `cd src && make qemu-nox`, then in xv6: `nulltest`, `vmtest`.

## Part I – Implementation
### Null pointer dereference
| File | Change |
|------|--------|
| `Makefile` | user programs, `_forktest` and `initcode` linked at `0x1000` (`-Ttext 0x1000`) instead of 0. |
| `exec.c` | address space is built starting at `sz = PGSIZE`, so page 0 stays unmapped. |
| `vm.c` `inituvm()`, `proc.c` `userinit()` | first process (initcode) also placed at `0x1000`. |
| `vm.c` `copyuvm()` | fork copies pages starting at `PGSIZE`. |
| `syscall.c` | `fetchint`, `fetchstr`, `argptr` reject pointers below `PGSIZE`, so the kernel never touches page 0 for a user. |

### Read-only pages
| File | Change |
|------|--------|
| `vm.c` | `setprotect()`: checks alignment, `len > 0`, range inside address space; clears/sets `PTE_W`; reloads `CR3` with `lcr3()`. |
| `sysproc.c`, `syscall.h/.c`, `usys.S`, `user.h`, `defs.h` | new system calls `mprotect` (22), `munprotect` (23). |
| fork inheritance | `copyuvm()` already copies PTE flags, so read-only pages stay read-only in the child. |

Illegal accesses cause a page fault (trap 14); `trap.c` kills the user process.

## Part II – Demonstration
- `nulltest.c`: reads `*NULL` -> `trap 14 ... addr 0x0--kill proc`.
- `vmtest.c` (each crash runs in a child; a pipe tells the parent whether it survived):
  1. read/write of `*NULL` kills the process; `write(1, NULL, 10)` returns -1.
  2. mprotect makes a page read-only (still readable, writes trap; inherited by fork); munprotect restores it.
  3. multi-page mprotect/munprotect.
  4. plain xv6 lets code be overwritten; after mprotect on the code page it traps.
  5. invalid arguments (unaligned, len <= 0, outside address space, page 0) return -1 and change nothing.
