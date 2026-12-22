#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  int pid;

  printf("Initial child count: %d\n", getchildcount());

  pid = fork();

  if (pid < 0) {
    printf("Fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    exit(0);
  }

  printf("After fork: %d\n", getchildcount());

  wait(0);

  printf("After wait: %d\n", getchildcount());

  exit(0);
}
