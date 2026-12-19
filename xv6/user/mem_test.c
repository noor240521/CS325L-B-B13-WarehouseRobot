#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int pid = getpid();

  printf("Process ID: %d\n", pid);

  char *p1 = sbrk(4096);
  if (p1 == (char *)-1) {
    printf("Allocation failed\n");
    exit(1);
  }

  char *p2 = sbrk(8192);
  if (p2 == (char *)-1) {
    printf("Allocation failed\n");
    exit(1);
  }

  printf("Peak Memory: %d bytes\n", getmemsize(pid));

  sbrk(-4096);

  printf("Peak Memory after reduction: %d bytes\n",
         getmemsize(pid));

  exit(0);
}