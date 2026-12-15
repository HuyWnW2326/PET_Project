/* arch/arm/cortex-m3/src/critical.c */

#include <stdint.h>

#include "arch/critical.h"

uint32_t critical_enter(void)
{
    uint32_t primask;

    /* The memory clobber keeps the compiler from moving accesses out of the section. */
    __asm volatile("mrs %0, primask\n\tcpsid i" : "=r"(primask) : : "memory");
    return primask;
}

void critical_exit(uint32_t primask)
{
    __asm volatile("msr primask, %0" : : "r"(primask) : "memory");
}
