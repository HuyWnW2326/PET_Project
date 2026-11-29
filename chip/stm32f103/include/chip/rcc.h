/* chip/stm32f103/include/chip/rcc.h */

#ifndef CHIP_RCC_H
#define CHIP_RCC_H

#include <stdbool.h>
#include <stdint.h>

#include "chip/hardware/rcc_regs.h"

/* Peripheral ID for rcc_enable() / rcc_disable() / rcc_reset().
 *
 *   bit:   6   5 | 4   3   2   1   0
 *          BUS   |        BIT
 *
 *   BUS (bits 6:5): which register set   0 = AHB  -> AHBENR (no RSTR)
 *                                        1 = APB1 -> APB1ENR / APB1RSTR
 *                                        2 = APB2 -> APB2ENR / APB2RSTR
 *   BIT (bits 4:0): bit position inside that ENR/RSTR register (0..31)
 *
 *   Example: RCC_USART1 = RCC_ID(BUS_APB2, 14) = (2 << 5) | 14 = 0x4E
 *            -> bit 14 of RCC_APB2ENR / RCC_APB2RSTR
 */

#define BUS_AHB  0U /* AHBENR */
#define BUS_APB1 1U /* APB1ENR, APB1RSTR */
#define BUS_APB2 2U /* APB2ENR, APB2RSTR */

#define RCC_ID(bus, bit) (((uint32_t)(bus) << 5) | (uint32_t)(bit))
#define RCC_ID_BUS(id)   ((((uint32_t)(id)) >> 5) & 0x3U)
#define RCC_ID_BIT(id)   (((uint32_t)(id)) & 0x1FU)

/* AHB (no reset register) */
#define RCC_DMA1 RCC_ID(BUS_AHB, RCC_AHBENR_DMA1EN_POS)
#define RCC_CRC  RCC_ID(BUS_AHB, RCC_AHBENR_CRCEN_POS)

/* APB1 */
#define RCC_TIM2   RCC_ID(BUS_APB1, RCC_APB1ENR_TIM2EN_POS)
#define RCC_TIM3   RCC_ID(BUS_APB1, RCC_APB1ENR_TIM3EN_POS)
#define RCC_TIM4   RCC_ID(BUS_APB1, RCC_APB1ENR_TIM4EN_POS)
#define RCC_WWDG   RCC_ID(BUS_APB1, RCC_APB1ENR_WWDGEN_POS)
#define RCC_SPI2   RCC_ID(BUS_APB1, RCC_APB1ENR_SPI2EN_POS)
#define RCC_USART2 RCC_ID(BUS_APB1, RCC_APB1ENR_USART2EN_POS)
#define RCC_USART3 RCC_ID(BUS_APB1, RCC_APB1ENR_USART3EN_POS)
#define RCC_I2C1   RCC_ID(BUS_APB1, RCC_APB1ENR_I2C1EN_POS)
#define RCC_I2C2   RCC_ID(BUS_APB1, RCC_APB1ENR_I2C2EN_POS)
#define RCC_USB    RCC_ID(BUS_APB1, RCC_APB1ENR_USBEN_POS)
#define RCC_CAN    RCC_ID(BUS_APB1, RCC_APB1ENR_CANEN_POS)

/* APB2 */
#define RCC_AFIO   RCC_ID(BUS_APB2, RCC_APB2ENR_AFIOEN_POS)
#define RCC_GPIOA  RCC_ID(BUS_APB2, RCC_APB2ENR_IOPAEN_POS)
#define RCC_GPIOB  RCC_ID(BUS_APB2, RCC_APB2ENR_IOPBEN_POS)
#define RCC_GPIOC  RCC_ID(BUS_APB2, RCC_APB2ENR_IOPCEN_POS)
#define RCC_GPIOD  RCC_ID(BUS_APB2, RCC_APB2ENR_IOPDEN_POS)
#define RCC_ADC1   RCC_ID(BUS_APB2, RCC_APB2ENR_ADC1EN_POS)
#define RCC_ADC2   RCC_ID(BUS_APB2, RCC_APB2ENR_ADC2EN_POS)
#define RCC_TIM1   RCC_ID(BUS_APB2, RCC_APB2ENR_TIM1EN_POS)
#define RCC_SPI1   RCC_ID(BUS_APB2, RCC_APB2ENR_SPI1EN_POS)
#define RCC_USART1 RCC_ID(BUS_APB2, RCC_APB2ENR_USART1EN_POS)

/* Mechanism only; the clock policy lives in clock.c. */

typedef enum
{
    RCC_OSC_HSI,
    RCC_OSC_HSE,
    RCC_OSC_PLL
} rcc_osc_t;

/* Peripheral clock and reset; id: RCC_<PERI> */
void rcc_enable(uint32_t id);
void rcc_disable(uint32_t id);
int rcc_reset(uint32_t id); /* -ERR_NOSYS for an AHB id: AHB has no reset register */

/* Oscillators (CR) */
int rcc_enable_osc(rcc_osc_t osc); /* -ERR_TIMEOUT if RDY does not rise */
void rcc_disable_osc(rcc_osc_t osc);
bool rcc_get_osc_ready(rcc_osc_t osc);
int rcc_set_hse_bypass(bool bypass); /* -ERR_BUSY while HSE is on */
void rcc_set_hsitrim(uint32_t hsitrim);
uint32_t rcc_get_hsical(void);

/* PLL (CFGR). Arguments: RCC_CFGR_PLLSRC_*, RCC_CFGR_PLLXTPRE_*, RCC_CFGR_PLLMUL_*. */
int rcc_config_pll(uint32_t pllsrc, uint32_t pllxtpre, uint32_t pllmul); /* -ERR_BUSY while on */
uint32_t rcc_get_pllsrc(void);
uint32_t rcc_get_pllxtpre(void);
uint32_t rcc_get_pllmul(void);

/* System clock switch (CFGR). sw: RCC_CFGR_SW_*; returns RCC_CFGR_SWS_*. */
int rcc_set_sw(uint32_t sw); /* -ERR_TIMEOUT if SWS does not follow */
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
