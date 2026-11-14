/* arch/arm/cortex-m3/include/arch/systick.h */

#ifndef ARCH_SYSTICK_H
#define ARCH_SYSTICK_H

#include <stdbool.h>
#include <stdint.h>

/* cpu_hz: processor clock (HCLK); the core does not know the chip's clock tree. */
int systick_init(uint32_t cpu_hz, uint32_t tick_hz);
void systick_enable(void);
void systick_disable(void);
void systick_enable_irq(void);
void systick_disable_irq(void);
uint32_t systick_get_value(void);
uint32_t systick_get_reload(void);
void systick_clear_value(void);
bool systick_get_flag(void);
uint32_t systick_get_calib(void);
uint32_t systick_get_ticks(void);

#endif /* ARCH_SYSTICK_H */
