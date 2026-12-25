#include "../../sdk/sdk.h"

#define KERNEL_LOAD_ADDR 0x00270000
#define HANDOFF_STACK    0x00200000

void main(void)
{
    // Cache controller initialization
    cache_init();

    if (cache_region(0x00002000, 0x003D6000, 1) < 0)
        for (;;);
    //cache_psram();
    jump(KERNEL_LOAD_ADDR);

    for (;;);
}
