/* chip/stm32f103/include/chip/hardware/usart_regs.h */

#ifndef CHIP_HARDWARE_USART_REGS_H
#define CHIP_HARDWARE_USART_REGS_H

#include <stdint.h>

#include "chip/memmap.h"

/* 16- or 32-bit access; clock: RCC_USARTx. */

typedef struct
{
    volatile uint32_t SR;   /* 0x00 */
    volatile uint32_t DR;   /* 0x04, undefined at reset */
    volatile uint32_t BRR;  /* 0x08 */
    volatile uint32_t CR1;  /* 0x0C */
    volatile uint32_t CR2;  /* 0x10 */
    volatile uint32_t CR3;  /* 0x14 */
    volatile uint32_t GTPR; /* 0x18, out of scope */
} usart_regs_t;

#define USART1 ((usart_regs_t *)USART1_BASE)
#define USART2 ((usart_regs_t *)USART2_BASE)
#define USART3 ((usart_regs_t *)USART3_BASE)

/* USART_SR */

#define USART_SR_PE_POS   0U /* read-only; cleared by reading SR then DR */
#define USART_SR_PE_MSK   (1UL << USART_SR_PE_POS)
#define USART_SR_FE_POS   1U /* read-only; cleared by reading SR then DR */
#define USART_SR_FE_MSK   (1UL << USART_SR_FE_POS)
#define USART_SR_NE_POS   2U /* read-only; cleared by reading SR then DR */
#define USART_SR_NE_MSK   (1UL << USART_SR_NE_POS)
#define USART_SR_ORE_POS  3U /* read-only; cleared by reading SR then DR */
#define USART_SR_ORE_MSK  (1UL << USART_SR_ORE_POS)
#define USART_SR_IDLE_POS 4U /* read-only; cleared by reading SR then DR */
#define USART_SR_IDLE_MSK (1UL << USART_SR_IDLE_POS)
#define USART_SR_RXNE_POS 5U /* rc_w0; cleared by reading DR */
#define USART_SR_RXNE_MSK (1UL << USART_SR_RXNE_POS)
#define USART_SR_TC_POS   6U /* rc_w0; cleared by reading SR then writing DR */
#define USART_SR_TC_MSK   (1UL << USART_SR_TC_POS)
#define USART_SR_TXE_POS  7U /* read-only; cleared by writing DR */
#define USART_SR_TXE_MSK  (1UL << USART_SR_TXE_POS)

/* USART_DR */

#define USART_DR_DR_POS 0U
#define USART_DR_DR_MSK (0x1FFUL << USART_DR_DR_POS)

/* USART_BRR */

#define USART_BRR_DIV_FRACTION_POS 0U
#define USART_BRR_DIV_FRACTION_MSK (0xFUL << USART_BRR_DIV_FRACTION_POS)
#define USART_BRR_DIV_MANTISSA_POS 4U
#define USART_BRR_DIV_MANTISSA_MSK (0xFFFUL << USART_BRR_DIV_MANTISSA_POS)

/* USART_CR1 */

#define USART_CR1_RE_POS     2U
#define USART_CR1_RE_MSK     (1UL << USART_CR1_RE_POS)
#define USART_CR1_TE_POS     3U
#define USART_CR1_TE_MSK     (1UL << USART_CR1_TE_POS)
#define USART_CR1_IDLEIE_POS 4U
#define USART_CR1_IDLEIE_MSK (1UL << USART_CR1_IDLEIE_POS)
#define USART_CR1_RXNEIE_POS 5U
#define USART_CR1_RXNEIE_MSK (1UL << USART_CR1_RXNEIE_POS)
#define USART_CR1_TCIE_POS   6U
#define USART_CR1_TCIE_MSK   (1UL << USART_CR1_TCIE_POS)
#define USART_CR1_TXEIE_POS  7U
#define USART_CR1_TXEIE_MSK  (1UL << USART_CR1_TXEIE_POS)
#define USART_CR1_PEIE_POS   8U
#define USART_CR1_PEIE_MSK   (1UL << USART_CR1_PEIE_POS)
#define USART_CR1_PS_POS     9U
#define USART_CR1_PS_MSK     (1UL << USART_CR1_PS_POS)
#define USART_CR1_PS_EVEN    0UL
#define USART_CR1_PS_ODD     1UL
#define USART_CR1_PCE_POS    10U
#define USART_CR1_PCE_MSK    (1UL << USART_CR1_PCE_POS)
#define USART_CR1_M_POS      12U /* parity takes the MSB of the frame */
#define USART_CR1_M_MSK      (1UL << USART_CR1_M_POS)
#define USART_CR1_M_8BIT     0UL
#define USART_CR1_M_9BIT     1UL
#define USART_CR1_UE_POS     13U
#define USART_CR1_UE_MSK     (1UL << USART_CR1_UE_POS)

/* USART_CR2 */

#define USART_CR2_STOP_POS 12U
#define USART_CR2_STOP_MSK (0x3UL << USART_CR2_STOP_POS)
#define USART_CR2_STOP_1   0UL
#define USART_CR2_STOP_2   2UL

/* USART_CR3 */

#define USART_CR3_EIE_POS  0U
#define USART_CR3_EIE_MSK  (1UL << USART_CR3_EIE_POS)
#define USART_CR3_DMAR_POS 6U
#define USART_CR3_DMAR_MSK (1UL << USART_CR3_DMAR_POS)
#define USART_CR3_DMAT_POS 7U
#define USART_CR3_DMAT_MSK (1UL << USART_CR3_DMAT_POS)

#endif /* CHIP_HARDWARE_USART_REGS_H */
