#include "kernel/types.h"
#include "user/user.h"

// Test for the setpriority system call (Noor, Member 1)
int
main(void)
{
  int pid = getpid();

  printf("prio_test: my pid is %d\n", pid);
  printf("setpriority(%d, 3) returned %d (should be 0)\n", pid, setpriority(pid, 3));
  printf("setpriority(%d, 99) returned %d (should be -1)\n", pid, setpriority(pid, 99));
  printf("setpriority(9999, 3) returned %d (should be -1)\n", setpriority(9999, 3));
  exit(0);
}
