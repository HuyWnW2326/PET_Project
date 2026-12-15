/* chip/stm32f103/include/chip/hardware/i2c_regs.h */

#ifndef CHIP_HARDWARE_I2C_REGS_H
#define CHIP_HARDWARE_I2C_REGS_H

#include <stdint.h>

#include "chip/memmap.h"

/* 16- or 32-bit access; clock: RCC_I2Cx. */

typedef struct
{
    volatile uint32_t CR1;   /* 0x00 */
    volatile uint32_t CR2;   /* 0x04 */
    volatile uint32_t OAR1;  /* 0x08, out of scope except bit 14 */
    volatile uint32_t OAR2;  /* 0x0C, out of scope */
    volatile uint32_t DR;    /* 0x10 */
    volatile uint32_t SR1;   /* 0x14, bits 15:8 rc_w0 */
    volatile uint32_t SR2;   /* 0x18, read-only; reading SR1 then SR2 clears ADDR */
    volatile uint32_t CCR;   /* 0x1C, write only while PE = 0 */
    volatile uint32_t TRISE; /* 0x20, write only while PE = 0 */
} i2c_regs_t;

#define I2C1 ((i2c_regs_t *)I2C1_BASE)
#define I2C2 ((i2c_regs_t *)I2C2_BASE)

/* I2C_CR1 */

#define I2C_CR1_PE_POS    0U /* master: never cleared before the end of a transfer */
#define I2C_CR1_PE_MSK    (1UL << I2C_CR1_PE_POS)
#define I2C_CR1_START_POS 8U /* no CR1 write until hardware clears it */
#define I2C_CR1_START_MSK (1UL << I2C_CR1_START_POS)
#define I2C_CR1_STOP_POS  9U /* no CR1 write until hardware clears it */
#define I2C_CR1_STOP_MSK  (1UL << I2C_CR1_STOP_POS)
#define I2C_CR1_ACK_POS   10U
#define I2C_CR1_ACK_MSK   (1UL << I2C_CR1_ACK_POS)
#define I2C_CR1_POS_POS   11U /* ACK acts on the next byte; set before the reception starts */
#define I2C_CR1_POS_MSK   (1UL << I2C_CR1_POS_POS)
#define I2C_CR1_SWRST_POS 15U /* clears every register */
#define I2C_CR1_SWRST_MSK (1UL << I2C_CR1_SWRST_POS)

/* I2C_CR2 */

#define I2C_CR2_FREQ_POS    0U /* PCLK1 in MHz, 2..36 */
#define I2C_CR2_FREQ_MSK    (0x3FUL << I2C_CR2_FREQ_POS)
#define I2C_CR2_ITERREN_POS 8U
#define I2C_CR2_ITERREN_MSK (1UL << I2C_CR2_ITERREN_POS)
#define I2C_CR2_ITEVTEN_POS 9U
#define I2C_CR2_ITEVTEN_MSK (1UL << I2C_CR2_ITEVTEN_POS)
#define I2C_CR2_ITBUFEN_POS 10U /* TxE and RxNE also raise the event interrupt */
#define I2C_CR2_ITBUFEN_MSK (1UL << I2C_CR2_ITBUFEN_POS)
#define I2C_CR2_DMAEN_POS   11U
#define I2C_CR2_DMAEN_MSK   (1UL << I2C_CR2_DMAEN_POS)
#define I2C_CR2_LAST_POS    12U /* master receiver: NACK after the byte following DMA EOT_1 */
#define I2C_CR2_LAST_MSK    (1UL << I2C_CR2_LAST_POS)

/* I2C_OAR1 */

#define I2C_OAR1_BIT14_POS 14U /* unnamed; must always be written as 1 */
#define I2C_OAR1_BIT14_MSK (1UL << I2C_OAR1_BIT14_POS)

/* I2C_DR */

#define I2C_DR_DR_POS 0U
#define I2C_DR_DR_MSK (0xFFUL << I2C_DR_DR_POS)

/* I2C_SR1 */

#define I2C_SR1_SB_POS   0U  /* cleared by reading SR1 then writing DR */
#define I2C_SR1_SB_MSK   (1UL << I2C_SR1_SB_POS)
#define I2C_SR1_ADDR_POS 1U  /* cleared by reading SR1 then SR2; not set after a NACK */
#define I2C_SR1_ADDR_MSK (1UL << I2C_SR1_ADDR_POS)
#define I2C_SR1_BTF_POS  2U  /* cleared by reading SR1 then reading or writing DR */
#define I2C_SR1_BTF_MSK  (1UL << I2C_SR1_BTF_POS)
#define I2C_SR1_RXNE_POS 6U  /* cleared by reading DR, but not while BTF is set */
#define I2C_SR1_RXNE_MSK (1UL << I2C_SR1_RXNE_POS)
#define I2C_SR1_TXE_POS  7U  /* cleared by writing DR, or by a START or STOP */
#define I2C_SR1_TXE_MSK  (1UL << I2C_SR1_TXE_POS)
#define I2C_SR1_BERR_POS 8U  /* rc_w0 */
#define I2C_SR1_BERR_MSK (1UL << I2C_SR1_BERR_POS)
#define I2C_SR1_ARLO_POS 9U  /* rc_w0 */
#define I2C_SR1_ARLO_MSK (1UL << I2C_SR1_ARLO_POS)
#define I2C_SR1_AF_POS   10U /* rc_w0 */
#define I2C_SR1_AF_MSK   (1UL << I2C_SR1_AF_POS)

/* I2C_SR2 */

#define I2C_SR2_MSL_POS  0U
#define I2C_SR2_MSL_MSK  (1UL << I2C_SR2_MSL_POS)
#define I2C_SR2_BUSY_POS 1U /* set while SDA or SCL is low, cleared by a STOP */
#define I2C_SR2_BUSY_MSK (1UL << I2C_SR2_BUSY_POS)
#define I2C_SR2_TRA_POS  2U
#define I2C_SR2_TRA_MSK  (1UL << I2C_SR2_TRA_POS)

/* I2C_CCR */

#define I2C_CCR_CCR_POS     0U /* min 4, or 1 with DUTY_16_9; max 0xFFF */
#define I2C_CCR_CCR_MSK     (0xFFFUL << I2C_CCR_CCR_POS)
#define I2C_CCR_DUTY_POS    14U
#define I2C_CCR_DUTY_MSK    (1UL << I2C_CCR_DUTY_POS)
#define I2C_CCR_DUTY_2      0UL /* fast mode: tlow = 2 * thigh = 2 * CCR * TPCLK1 */
#define I2C_CCR_DUTY_16_9   1UL /* fast mode: tlow = 16 * CCR, thigh = 9 * CCR (TPCLK1) */
#define I2C_CCR_FS_POS      15U
#define I2C_CCR_FS_MSK      (1UL << I2C_CCR_FS_POS)
#define I2C_CCR_FS_STANDARD 0UL /* tlow = thigh = CCR * TPCLK1 */
#define I2C_CCR_FS_FAST     1UL

/* I2C_TRISE */

#define I2C_TRISE_TRISE_POS 0U /* maximum SCL rise time in PCLK1 cycles, + 1 */
#define I2C_TRISE_TRISE_MSK (0x3FUL << I2C_TRISE_TRISE_POS)

#endif /* CHIP_HARDWARE_I2C_REGS_H */
