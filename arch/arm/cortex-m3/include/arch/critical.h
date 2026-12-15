/* arch/arm/cortex-m3/include/arch/critical.h */

#ifndef ARCH_CRITICAL_H
#define ARCH_CRITICAL_H

#include <stdint.h>

/* Mask every configurable interrupt and return the previous PRIMASK. Nests, and may be used in
 * an ISR. Keep the section short and bounded: no waiting on hardware, no blocking call. */
uint32_t critical_enter(void);

/* Write back the value returned by the matching critical_enter(), in the same function.
 * Interrupts come back only if they were enabled before that call. */
void critical_exit(uint32_t primask);

#endif /* ARCH_CRITICAL_H */
