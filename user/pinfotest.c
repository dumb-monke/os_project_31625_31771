// pinfotest: check getpinfo() on good and bad arguments.
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pinfo.h"
#include "user/user.h"

static int failures = 0;

static void
check(char *what, int got, int want)
{
  if (got != want) {
    printf("FAIL %s: got %d, want %d\n", what, got, want);
    failures++;
  } else {
    printf("ok   %s: %d\n", what, got);
  }
}

int
main(void)
{
  static struct pinfo info[NPROC];
  int n;

  // Normal call: at least init, sh and this program.
  n = getpinfo(info, NPROC);
  if (n < 3) {
    printf("FAIL normal call returned %d\n", n);
    failures++;
  } else {
    printf("ok   normal call: %d records\n", n);
  }

  check("max = 1", getpinfo(info, 1), 1);
  check("max = 0", getpinfo(info, 0), 0);
  check("max = -1", getpinfo(info, -1), -1);

  // Bad pointers must return -1 and must not panic the kernel.
  check("null pointer", getpinfo(0, NPROC), -1);
  check("kernel address", getpinfo((struct pinfo *)0x80000000L, NPROC), -1);
  check("address past sz", getpinfo((struct pinfo *)(sbrk(0) + 4096 * 10), NPROC), -1);
  check("read-only text", getpinfo((struct pinfo *)main, NPROC), -1);

  if (failures == 0)
    printf("pinfotest: OK\n");
  else
    printf("pinfotest: %d FAILED\n", failures);
  exit(failures != 0);
}
