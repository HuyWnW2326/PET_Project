/* arch/arm/cortex-m3/include/arch/systick.h */

#ifndef ARCH_SYSTICK_H
#define ARCH_SYSTICK_H

#include <stdbool.h>
#include <stdint.h>

/* Load the reload value for tick_hz from the processor clock; the counter stays stopped.
 * cpu_hz: HCLK, passed in because the core does not know the chip's clock tree. */
int systick_init(uint32_t cpu_hz, uint32_t tick_hz); /* -ERR_INVAL if tick_hz is out of range */

/* Counter and its interrupt. */
void systick_enable(void);
void systick_disable(void);
void systick_enable_irq(void);
void systick_disable_irq(void);

/* Current and reload values; any write to the current value clears it. */
uint32_t systick_get_value(void);
uint32_t systick_get_reload(void);
void systick_clear_value(void);

/* COUNTFLAG: true once the counter has reached 0 since the last read; reading clears it. */
bool systick_get_flag(void);
uint32_t systick_get_calib(void);

/* Ticks counted by the default SysTick_Handler; an RTOS port replaces that handler. */
uint32_t systick_get_ticks(void);

#endif /* ARCH_SYSTICK_H */
