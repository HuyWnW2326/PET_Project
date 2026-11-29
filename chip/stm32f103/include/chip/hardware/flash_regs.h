/* chip/stm32f103/include/chip/hardware/flash_regs.h */

#ifndef CHIP_HARDWARE_FLASH_REGS_H
#define CHIP_HARDWARE_FLASH_REGS_H

#include <stdint.h>

#include "chip/memmap.h"

/* 32-bit access only; always clocked. */

typedef struct
{
    volatile uint32_t ACR;     /* 0x00 */
    volatile uint32_t KEYR;    /* 0x04, write-only */
    volatile uint32_t OPTKEYR; /* 0x08, out of scope */
    volatile uint32_t SR;      /* 0x0C */
    volatile uint32_t CR;      /* 0x10 */
    volatile uint32_t AR;      /* 0x14, write-only */
    uint32_t RESERVED0;        /* 0x18 */
    volatile uint32_t OBR;     /* 0x1C, read-only */
    volatile uint32_t WRPR;    /* 0x20, read-only */
} flash_regs_t;

#define FLASH ((flash_regs_t *)FLASH_BASE)

/* FLASH_ACR */

#define FLASH_ACR_LATENCY_POS 0U
#define FLASH_ACR_LATENCY_MSK (0x7UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_WS0 0UL /* 0 < SYSCLK <= 24 MHz */
#define FLASH_ACR_LATENCY_WS1 1UL /* 24 MHz < SYSCLK <= 48 MHz */
#define FLASH_ACR_LATENCY_WS2 2UL /* 48 MHz < SYSCLK <= 72 MHz */

#define FLASH_ACR_PRFTBE_POS 4U
#define FLASH_ACR_PRFTBE_MSK (1UL << FLASH_ACR_PRFTBE_POS)
#define FLASH_ACR_PRFTBS_POS 5U /* r */
#define FLASH_ACR_PRFTBS_MSK (1UL << FLASH_ACR_PRFTBS_POS)

/* FLASH_KEYR */

#define FLASH_KEYR_FKEYR_POS 0U
#define FLASH_KEYR_FKEYR_MSK (0xFFFFFFFFUL << FLASH_KEYR_FKEYR_POS)
#define FLASH_KEYR_KEY1      0x45670123UL /* KEY1 then KEY2; a wrong key locks CR until reset */
#define FLASH_KEYR_KEY2      0xCDEF89ABUL

/* FLASH_SR */

#define FLASH_SR_BSY_POS      0U /* read-only; set one cycle after STRT (erratum) */
#define FLASH_SR_BSY_MSK      (1UL << FLASH_SR_BSY_POS)
#define FLASH_SR_PGERR_POS    2U /* rc_w1 */
#define FLASH_SR_PGERR_MSK    (1UL << FLASH_SR_PGERR_POS)
#define FLASH_SR_WRPRTERR_POS 4U /* rc_w1 */
#define FLASH_SR_WRPRTERR_MSK (1UL << FLASH_SR_WRPRTERR_POS)
#define FLASH_SR_EOP_POS      5U /* rc_w1 */
#define FLASH_SR_EOP_MSK      (1UL << FLASH_SR_EOP_POS)

/* FLASH_CR */

#define FLASH_CR_PG_POS   0U
#define FLASH_CR_PG_MSK   (1UL << FLASH_CR_PG_POS)
#define FLASH_CR_PER_POS  1U
#define FLASH_CR_PER_MSK  (1UL << FLASH_CR_PER_POS)
#define FLASH_CR_STRT_POS 6U
#define FLASH_CR_STRT_MSK (1UL << FLASH_CR_STRT_POS)
#define FLASH_CR_LOCK_POS 7U /* write 1 to lock */
#define FLASH_CR_LOCK_MSK (1UL << FLASH_CR_LOCK_POS)

/* FLASH_AR */

#define FLASH_AR_FAR_POS 0U /* any address inside the page to erase */
#define FLASH_AR_FAR_MSK (0xFFFFFFFFUL << FLASH_AR_FAR_POS)

/* FLASH_OBR */

#define FLASH_OBR_OPTERR_POS 0U
#define FLASH_OBR_OPTERR_MSK (1UL << FLASH_OBR_OPTERR_POS)
#define FLASH_OBR_RDPRT_POS  1U
#define FLASH_OBR_RDPRT_MSK  (1UL << FLASH_OBR_RDPRT_POS)
#define FLASH_OBR_USER_POS   2U
#define FLASH_OBR_USER_MSK   (0xFFUL << FLASH_OBR_USER_POS)
#define FLASH_OBR_WDG_SW_POS 2U /* part of USER: 0 = hardware watchdog, 1 = software */
#define FLASH_OBR_WDG_SW_MSK (1UL << FLASH_OBR_WDG_SW_POS)
#define FLASH_OBR_DATA0_POS  10U
#define FLASH_OBR_DATA0_MSK  (0xFFUL << FLASH_OBR_DATA0_POS)
#define FLASH_OBR_DATA1_POS  18U
#define FLASH_OBR_DATA1_MSK  (0xFFUL << FLASH_OBR_DATA1_POS)

/* FLASH_WRPR */

#define FLASH_WRPR_WRP_POS 0U /* one bit per 4 pages, 0 = protected */
#define FLASH_WRPR_WRP_MSK (0xFFFFFFFFUL << FLASH_WRPR_WRP_POS)

#endif /* CHIP_HARDWARE_FLASH_REGS_H */
