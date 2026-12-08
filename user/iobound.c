#include "kernel/types.h"
#include "user/user.h"

#define BURST 100000

int
main(void)
{
    volatile unsigned long x = 0;
    int i;

    for(;;){
        for(i = 0 ; i < BURST; i++)
            x++;
        pause(1);
    }
    exit(0);
}