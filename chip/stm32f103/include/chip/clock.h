/* chip/stm32f103/include/chip/clock.h */

#ifndef CHIP_CLOCK_H
#define CHIP_CLOCK_H

#include <stdint.h>

/* Clock policy on top of rcc.c and flash.c. The target frequencies are chosen at build time in
 * config.h (ARCHITECTURE.md §4.1). */

/* Bring the clock tree from the reset state (HSI 8 MHz) to CONFIG_SYSCLK_HZ. Call once, from
 * main(), before any driver. Returns 0, or -ERR_TIMEOUT if HSE or the PLL did not start; the
 * chip then keeps running on HSI 8 MHz. */
int clock_init(void);

/* Frequencies in Hz, computed from the RCC registers. Only the HSE crystal frequency comes from
 * CONFIG_HSE_FREQ_HZ, since the hardware cannot measure it. */
uint32_t clock_get_sysclk(void);
uint32_t clock_get_hclk(void);    /* AHB, core, SysTick, DMA */
uint32_t clock_get_pclk1(void);   /* APB1 peripherals */
uint32_t clock_get_pclk2(void);   /* APB2 peripherals */
uint32_t clock_get_timclk1(void); /* TIM2..TIM4: PCLK1, x2 when the APB1 prescaler is not 1 */
uint32_t clock_get_timclk2(void); /* TIM1: PCLK2, x2 when the APB2 prescaler is not 1 */
uint32_t clock_get_adcclk(void);
uint32_t clock_get_usbclk(void); /* USB works only at exactly 48 MHz; 0 while the PLL is off */

#endif /* CHIP_CLOCK_H */
