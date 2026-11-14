/* chip/stm32f103/include/chip/rcc.h */

#ifndef CHIP_RCC_H
#define CHIP_RCC_H

#include <stdbool.h>
#include <stdint.h>

#include "chip/peripheral_id.h"
#include "chip/rcc_regs.h"

/* Mechanism only: each function does one thing to the RCC registers. The clock policy
 * (which sources, which prescalers, the 72 MHz sequence) lives in clock.c. */

typedef enum
{
    RCC_OSC_HSI,
    RCC_OSC_HSE,
    RCC_OSC_PLL
} rcc_osc_t;

/* Peripheral clock and reset (AHBENR, APB1ENR, APB2ENR, APB1RSTR, APB2RSTR).
 * id: RCC_<PERI> from "chip/peripheral_id.h". */
void rcc_enable(uint32_t id);
void rcc_disable(uint32_t id);
int rcc_reset(uint32_t id); /* -ERR_NOSYS for AHB: it has no reset register */

/* Oscillators (CR) */
int rcc_enable_osc(rcc_osc_t osc); /* waits for RDY: -ERR_TIMEOUT */
void rcc_disable_osc(rcc_osc_t osc);
bool rcc_get_osc_ready(rcc_osc_t osc);
int rcc_set_hse_bypass(bool bypass); /* -ERR_BUSY while HSE is on */
void rcc_set_hsitrim(uint32_t hsitrim);
uint32_t rcc_get_hsical(void);

/* PLL (CFGR). Arguments: RCC_CFGR_PLLSRC_*, RCC_CFGR_PLLXTPRE_*, RCC_CFGR_PLLMUL_*.
 * rcc_config_pll() returns -ERR_BUSY while the PLL is on. */
int rcc_config_pll(uint32_t pllsrc, uint32_t pllxtpre, uint32_t pllmul);
uint32_t rcc_get_pllsrc(void);
uint32_t rcc_get_pllxtpre(void);
uint32_t rcc_get_pllmul(void);

/* System clock switch (CFGR). sw: RCC_CFGR_SW_*; returns RCC_CFGR_SWS_*. */
int rcc_set_sw(uint32_t sw); /* waits until SWS follows: -ERR_TIMEOUT */
uint32_t rcc_get_sws(void);

/* Bus and peripheral prescalers (CFGR). Arguments: RCC_CFGR_<FIELD>_*. */
void rcc_set_hpre(uint32_t hpre);
void rcc_set_ppre1(uint32_t ppre1);
void rcc_set_ppre2(uint32_t ppre2);
void rcc_set_adcpre(uint32_t adcpre);
int rcc_set_usbpre(uint32_t usbpre); /* -ERR_BUSY while the USB clock is enabled */
uint32_t rcc_get_hpre(void);
uint32_t rcc_get_ppre1(void);
uint32_t rcc_get_ppre2(void);
uint32_t rcc_get_adcpre(void);
uint32_t rcc_get_usbpre(void);

#endif /* CHIP_RCC_H */
