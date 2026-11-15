/* chip/stm32f103/src/afio.c */

#include <stdint.h>

#include "arch/reg.h"
#include "chip/afio.h"
#include "chip/afio_regs.h"
#include "chip/peripheral_id.h"
#include "chip/rcc.h"
#include "lib/err.h"

/* Build-time checks of the config.h values (RM0008 §9.3, §9.4.2; DS5319 LQFP48 pinout). */

#if (AFIO_SPI1_REMAP != 0) && (AFIO_SPI1_REMAP != 1)
#error "CONFIG_STM32_SPI1_REMAP must be 0 or 1"
#endif
#if (AFIO_I2C1_REMAP != 0) && (AFIO_I2C1_REMAP != 1)
#error "CONFIG_STM32_I2C1_REMAP must be 0 or 1"
#endif
#if (AFIO_USART1_REMAP != 0) && (AFIO_USART1_REMAP != 1)
#error "CONFIG_STM32_USART1_REMAP must be 0 or 1"
#endif
#if (AFIO_TIM1_REMAP != 0) && (AFIO_TIM1_REMAP != 1)
#error "CONFIG_STM32_TIM1_REMAP must be 0 or 1 (full remap needs port E)"
#endif
#if (AFIO_TIM2_REMAP < 0) || (AFIO_TIM2_REMAP > 3)
#error "CONFIG_STM32_TIM2_REMAP must be 0..3"
#endif
#if (AFIO_TIM3_REMAP != 0) && (AFIO_TIM3_REMAP != 2)
#error "CONFIG_STM32_TIM3_REMAP must be 0 or 2 (full remap needs PC6..PC9)"
#endif
#if (AFIO_CAN_REMAP != 0) && (AFIO_CAN_REMAP != 2)
#error "CONFIG_STM32_CAN_REMAP must be 0 or 2 (PD0/PD1 are not available on the LQFP48)"
#endif
#if (AFIO_SWJ_CFG != 0) && (AFIO_SWJ_CFG != 1) && (AFIO_SWJ_CFG != 2)
#error "CONFIG_STM32_SWJ_CFG must be 0, 1 or 2 (4 would turn the debugger off)"
#endif

#if defined(CONFIG_STM32_USART2_REMAP) || defined(CONFIG_STM32_USART3_REMAP) || \
    defined(CONFIG_STM32_TIM4_REMAP) || defined(CONFIG_STM32_PD01_REMAP)
#error "this remap moves pins the LQFP48 does not have, or the HSE crystal pins"
#endif

/* Remaps onto PA15/PB3 need SWD only; onto PB4 need NJTRST released at least. */
#if ((AFIO_SPI1_REMAP == 1) || (AFIO_TIM2_REMAP == 1) || (AFIO_TIM2_REMAP == 3)) && \
    (AFIO_SWJ_CFG != 2)
#error "SPI1 or TIM2 remap uses PA15/PB3: set CONFIG_STM32_SWJ_CFG to 2 (SWD only)"
#endif
#if (AFIO_TIM3_REMAP == 2) && (AFIO_SWJ_CFG == 0)
#error "TIM3 partial remap uses PB4: set CONFIG_STM32_SWJ_CFG to 1 or 2"
#endif

#define AFIO_MAPR_VALUE                                            \
    (((uint32_t)AFIO_SPI1_REMAP << AFIO_MAPR_SPI1_REMAP_POS) |     \
     ((uint32_t)AFIO_I2C1_REMAP << AFIO_MAPR_I2C1_REMAP_POS) |     \
     ((uint32_t)AFIO_USART1_REMAP << AFIO_MAPR_USART1_REMAP_POS) | \
     ((uint32_t)AFIO_TIM1_REMAP << AFIO_MAPR_TIM1_REMAP_POS) |     \
     ((uint32_t)AFIO_TIM2_REMAP << AFIO_MAPR_TIM2_REMAP_POS) |     \
     ((uint32_t)AFIO_TIM3_REMAP << AFIO_MAPR_TIM3_REMAP_POS) |     \
     ((uint32_t)AFIO_CAN_REMAP << AFIO_MAPR_CAN_REMAP_POS) |       \
     ((uint32_t)AFIO_SWJ_CFG << AFIO_MAPR_SWJ_CFG_POS))

#define AFIO_NLINES 16U

void afio_init(void)
{
    rcc_enable(RCC_AFIO);
    /* Whole-register write, no read: SWJ_CFG reads back undefined (RM0008 §9.4.2). */
    reg_write32(&AFIO->MAPR, AFIO_MAPR_VALUE);
}

void afio_set_exti(uint32_t line, uint32_t exti)
{
    BSP_ASSERT(line < AFIO_NLINES);
    BSP_ASSERT(exti <= AFIO_EXTICR1_EXTI_PC);
    BSP_ASSERT((exti != AFIO_EXTICR1_EXTI_PC) || (line >= 13U)); /* LQFP48: PC13..PC15 only */

    uint32_t shift = (line & 3U) * 4U;

    rcc_enable(RCC_AFIO);
    reg_modify32(&AFIO->EXTICR[line / 4U], 0xFUL << shift, exti << shift);
}

uint32_t afio_get_exti(uint32_t line)
{
    BSP_ASSERT(line < AFIO_NLINES);

    uint32_t shift = (line & 3U) * 4U;

    return (reg_read32(&AFIO->EXTICR[line / 4U]) >> shift) & 0xFUL;
}
