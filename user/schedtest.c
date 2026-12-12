#include "kernel/types.h"
#include "kernel/pinfo.h"
#include "kernel/param.h"
#include "user/user.h"

#define NCHILD 3
#define TEST_TICKS 100

int
main(int argc, char *argv[])
{
  int pids[NCHILD];
  int i, n;
  struct pinfo info[NPROC];
  char *spin_argv[] = {"spin", 0};
  char *io_argv[] = {"iobound", 0};

  if (argc != 2 ||
      (strcmp(argv[1], "spin") != 0 &&
       strcmp(argv[1], "mixed") != 0)) {
    printf("Usage: schedtest spin|mixed\n");
    exit(1);
  }

  for (i = 0; i < NCHILD; i++) {
    int pid = fork();

    if (pid < 0) {
      printf("schedtest: fork failed\n");
      for (int j = 0; j < i; j++)
        kill(pids[j]);
      for (int j = 0; j < i; j++)
        wait(0);
      exit(1);
    }

    if (pid == 0) {
      if (strcmp(argv[1], "mixed") == 0 && i == 2)
        exec("iobound", io_argv);
      else
        exec("spin", spin_argv);

      printf("schedtest: exec failed\n");
      exit(1);
    }

    pids[i] = pid;
  }

  // Let all three children run for the measurement interval.
  pause(TEST_TICKS);

  n = getpinfo(info, NPROC);
  if (n < 0) {
    printf("schedtest: getpinfo failed\n");
    for (i = 0; i < NCHILD; i++)
      kill(pids[i]);
    for (i = 0; i < NCHILD; i++)
      wait(0);
    exit(1);
  }

  printf("pid,name,tickets,rticks,nsched\n");

  for (i = 0; i < NCHILD; i++) {
    for (int j = 0; j < n; j++) {
      if (info[j].pid == pids[i]) {
        printf("%d,%s,%d,%d,%d\n",
               info[j].pid,
               info[j].name,
               info[j].tickets,
               info[j].rticks,
               info[j].nsched);
        break;
      }
    }
  }

  // Stop the workloads and reap the children.
  for (i = 0; i < NCHILD; i++)
    kill(pids[i]);

  for (i = 0; i < NCHILD; i++)
    wait(0);

  exit(0);
}

