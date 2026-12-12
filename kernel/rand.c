#include "types.h"
#include "riscv.h"
#include "spinlock.h"
#include "defs.h"

static struct spinlock randlock;
static uint randstate;

void
randinit(void)
{
  initlock(&randlock, "rand");
  randstate = 31625;
}

uint
random(void)
{
  uint x;

  acquire(&randlock);

  x = randstate;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;

  randstate = x;

  release(&randlock);

  return x;
}
