// schedtest: run workload children for T ticks, then print one CSV line
// per child: pid,name,tickets,rticks,nsched. Then kill and reap them.
//
// Usage:
//   schedtest spin                 3 spin, 10 tickets each, 100 ticks (M2 baseline)
//   schedtest mixed                2 spin + 1 iobound, 100 ticks       (M2 baseline)
//   schedtest T t1 t2 ...          one child per ticket count, run for T ticks.
//                                  A ticket count prefixed with 'i' (e.g. i10)
//                                  starts an iobound child instead of spin.
//   e.g.  schedtest 500 10 30      two spins with 10 and 30 tickets for 500 ticks
//         schedtest 1000 10 i10    a spin and an iobound with 10 tickets each
#include "kernel/types.h"
#include "kernel/pinfo.h"
#include "kernel/param.h"
#include "user/user.h"

#define MAXCHILD 16

static void
usage(void)
{
  printf("usage: schedtest spin|mixed\n");
  printf("       schedtest T tickets1 tickets2 ...   (prefix i for iobound, e.g. i10)\n");
  exit(1);
}

int
main(int argc, char *argv[])
{
  int pids[MAXCHILD], tickets[MAXCHILD], isio[MAXCHILD];
  int nchild = 0, T, i, j, n;
  static struct pinfo info[NPROC];
  char *spin_argv[] = {"spin", 0};
  char *io_argv[] = {"iobound", 0};

  if (argc == 2 && strcmp(argv[1], "spin") == 0) {
    T = 100;
    nchild = 3;
    for (i = 0; i < 3; i++) { tickets[i] = 10; isio[i] = 0; }
  } else if (argc == 2 && strcmp(argv[1], "mixed") == 0) {
    T = 100;
    nchild = 3;
    for (i = 0; i < 3; i++) { tickets[i] = 10; isio[i] = (i == 2); }
  } else if (argc >= 3 && argc - 2 <= MAXCHILD) {
    T = atoi(argv[1]);
    if (T <= 0)
      usage();
    for (i = 2; i < argc; i++) {
      char *s = argv[i];
      isio[nchild] = (s[0] == 'i');
      tickets[nchild] = atoi(isio[nchild] ? s + 1 : s);
      if (tickets[nchild] < 1 || tickets[nchild] > 1000) {
        printf("schedtest: tickets must be 1..1000: %s\n", s);
        exit(1);
      }
      nchild++;
    }
  } else {
    usage();
  }

  for (i = 0; i < nchild; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("schedtest: fork failed\n");
      for (j = 0; j < i; j++)
        kill(pids[j]);
      for (j = 0; j < i; j++)
        wait(0);
      exit(1);
    }
    if (pid == 0) {
      // Set tickets in the child before exec: exec keeps the same
      // struct proc, so the workload runs with these tickets.
      if (settickets(tickets[i]) < 0) {
        printf("schedtest: settickets(%d) failed\n", tickets[i]);
        exit(1);
      }
      if (isio[i])
        exec("iobound", io_argv);
      else
        exec("spin", spin_argv);
      printf("schedtest: exec failed\n");
      exit(1);
    }
    pids[i] = pid;
  }

  // Let the children run for the measurement interval.
  pause(T);

  n = getpinfo(info, NPROC);
  if (n < 0)
    printf("schedtest: getpinfo failed\n");

  printf("pid,name,tickets,rticks,nsched\n");
  for (i = 0; i < nchild && n > 0; i++) {
    for (j = 0; j < n; j++) {
      if (info[j].pid == pids[i]) {
        printf("%d,%s,%d,%d,%d\n", info[j].pid, info[j].name,
               info[j].tickets, info[j].rticks, info[j].nsched);
        break;
      }
    }
  }

  // Stop the workloads and reap the children.
  for (i = 0; i < nchild; i++)
    kill(pids[i]);
  for (i = 0; i < nchild; i++)
    wait(0);

  exit(n < 0);
}