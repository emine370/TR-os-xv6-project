// nulltest: dereference a null pointer.
// On Linux this prints "Segmentation fault". On original xv6 it prints
// whatever bytes are at address 0 (the program's own code). With page 0
// unmapped, xv6 now traps (trap 14 = page fault) and kills the process.
#include "types.h"
#include "stat.h"
#include "user.h"

int
main(int argc, char *argv[])
{
  volatile int *p = (volatile int*)atoi("0");   // null pointer

  printf(1, "nulltest: reading *NULL ...\n");
  printf(1, "nulltest: *NULL = %x  (should NOT be printed)\n", *p);
  exit();
}
