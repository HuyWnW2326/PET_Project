/* chip/stm32f103/include/chip/peripheral_id.h */

#ifndef CHIP_PERIPHERAL_ID_H
#define CHIP_PERIPHERAL_ID_H

#include <stdint.h>

#include "chip/rcc_regs.h"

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

#endif /* CHIP_PERIPHERAL_ID_H */
