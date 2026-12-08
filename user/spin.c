#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
    volatile unsigned long x = 0;

    for(;;)
        x++;
    exit(0);
}