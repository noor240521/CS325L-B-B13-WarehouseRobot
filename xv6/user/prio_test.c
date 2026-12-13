#include "kernel/types.h"
#include "user/user.h"

// Test for setpriority and the priority scheduler (Noor, Member 1).
// Run xv6 with one CPU:  make qemu CPUS=1
// Three children do the same work at priorities 8, 5 and 2.
// The most urgent child (smallest number) must finish first.

void
work(int prio)
{
  volatile int i;

  for(i = 0; i < 30000000; i++)
    ;
  printf("child with priority %d finished\n", prio);
}

int
main(void)
{
  int pid = getpid();
  int prios[3] = {8, 5, 2};
  int i;

  // Part 1: check the system call
  printf("prio_test: my pid is %d\n", pid);
  printf("setpriority(%d, 3) returned %d (should be 0)\n", pid, setpriority(pid, 3));
  printf("setpriority(%d, 99) returned %d (should be -1)\n", pid, setpriority(pid, 99));
  printf("setpriority(9999, 3) returned %d (should be -1)\n", setpriority(9999, 3));

  // Part 2: check the scheduler
  printf("\nScheduler test: 3 children with priorities 8, 5, 2\n");
  setpriority(pid, 1);   // the parent stays the most urgent until it waits

  for(i = 0; i < 3; i++){
    int child = fork();
    if(child < 0){
      printf("fork failed\n");
      exit(1);
    }
    if(child == 0){
      work(prios[i]);
      exit(0);
    }
    setpriority(child, prios[i]);   // the parent sets the child's priority
  }

  for(i = 0; i < 3; i++)
    wait(0);

  printf("Expected order with the priority scheduler: 2, then 5, then 8\n");
  exit(0);
}
