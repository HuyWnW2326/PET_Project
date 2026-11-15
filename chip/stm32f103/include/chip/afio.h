/* chip/stm32f103/include/chip/afio.h */

#ifndef CHIP_AFIO_H
#define CHIP_AFIO_H

#include <stdint.h>

#include "chip/afio_regs.h"

/* Effective AFIO_MAPR field values: the CONFIG_STM32_<FIELD> value from config.h, or the default
 * when the line is absent. chip/pinmap.h picks the pins from these same values, so pins and remap
 * always agree (CODING_STANDARD §8.1). Allowed values are checked in afio.c. */

#ifdef CONFIG_STM32_SPI1_REMAP
#define AFIO_SPI1_REMAP CONFIG_STM32_SPI1_REMAP
#else
#define AFIO_SPI1_REMAP 0
#endif

#ifdef CONFIG_STM32_I2C1_REMAP
#define AFIO_I2C1_REMAP CONFIG_STM32_I2C1_REMAP
#else
#define AFIO_I2C1_REMAP 0
#endif

#ifdef CONFIG_STM32_USART1_REMAP
#define AFIO_USART1_REMAP CONFIG_STM32_USART1_REMAP
#else
#define AFIO_USART1_REMAP 0
#endif

#ifdef CONFIG_STM32_TIM1_REMAP
#define AFIO_TIM1_REMAP CONFIG_STM32_TIM1_REMAP
#else
#define AFIO_TIM1_REMAP 0
#endif

#ifdef CONFIG_STM32_TIM2_REMAP
#define AFIO_TIM2_REMAP CONFIG_STM32_TIM2_REMAP
#else
#define AFIO_TIM2_REMAP 0
#endif

#ifdef CONFIG_STM32_TIM3_REMAP
#define AFIO_TIM3_REMAP CONFIG_STM32_TIM3_REMAP
#else
#define AFIO_TIM3_REMAP 0
#endif

#ifdef CONFIG_STM32_CAN_REMAP
#define AFIO_CAN_REMAP CONFIG_STM32_CAN_REMAP
#else
#define AFIO_CAN_REMAP 0
#endif

#ifdef CONFIG_STM32_SWJ_CFG
#define AFIO_SWJ_CFG CONFIG_STM32_SWJ_CFG
#else
#define AFIO_SWJ_CFG 2 /* SWD only */
#endif

/* Enable the AFIO clock and write AFIO_MAPR once from the values above. Call from main() right
 * after clock_init(), before any gpio_config(). */
void afio_init(void);

/* Select the port that drives EXTI line `line` (0..15). exti: AFIO_EXTICR1_EXTI_PA..PC; port D
 * has no EXTI-capable pin on the LQFP48. Read-modify-write: call at initialisation. */
void afio_set_exti(uint32_t line, uint32_t exti);
uint32_t afio_get_exti(uint32_t line);

#endif /* CHIP_AFIO_H */
