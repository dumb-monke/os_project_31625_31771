// ps: list processes using the getpinfo() system call.
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pinfo.h"
#include "user/user.h"

// Must match enum procstate in kernel/proc.h.
static char *states[] = {
  "unused", "used", "sleep", "runble", "run", "zombie",
};

// Print s left-aligned in a field of the given width.
static void
pad(char *s, int width)
{
  int n = strlen(s);
  printf("%s", s);
  while (n++ < width)
    printf(" ");
}

int
main(int argc, char *argv[])
{
  static struct pinfo info[NPROC];
  char *state;
  int n, i;

  n = getpinfo(info, NPROC);
  if (n < 0) {
    fprintf(2, "ps: getpinfo failed\n");
    exit(1);
  }

  printf("PID\tSTATE   NAME            SYSCALLS\tRTICKS\tNSCHED\tTICKETS\n");
  for (i = 0; i < n; i++) {
    if (info[i].state >= 0 && info[i].state < sizeof(states) / sizeof(states[0]))
      state = states[info[i].state];
    else
      state = "???";
    printf("%d\t", info[i].pid);
    pad(state, 8);
    pad(info[i].name, 16);
    printf("%d\t%d\t%d\t%d\n", info[i].nsyscall , info[i].rticks , info[i].nsched, info[i].tickets);
  }
  exit(0);
}
