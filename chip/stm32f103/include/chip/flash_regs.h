/* chip/stm32f103/include/chip/flash_regs.h */

#ifndef CHIP_FLASH_REGS_H
#define CHIP_FLASH_REGS_H

#include <stdint.h>

#include "chip/memmap.h"

/* PM0075 §3 (RM0008 §3.3.3 describes FLASH_ACR only). The Flash interface registers accept
 * 32-bit accesses only. */

typedef struct
{
    volatile uint32_t ACR;     /* 0x00 */
    volatile uint32_t KEYR;    /* 0x04 */
    volatile uint32_t OPTKEYR; /* 0x08, option-byte writes are out of scope: no field macros */
    volatile uint32_t SR;      /* 0x0C */
    volatile uint32_t CR;      /* 0x10 */
    volatile uint32_t AR;      /* 0x14 */
    uint32_t RESERVED0;        /* 0x18 */
    volatile uint32_t OBR;     /* 0x1C */
    volatile uint32_t WRPR;    /* 0x20 */
} flash_regs_t;

#define FLASH ((flash_regs_t *)FLASH_BASE)

/* FLASH_ACR (PM0075 §3.1), reset value 0x0000 0030. HLFCYA (bit 3) is out of scope. */

#define FLASH_ACR_LATENCY_POS 0U
#define FLASH_ACR_LATENCY_MSK (0x7UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_WS0 0UL /* 0 < SYSCLK <= 24 MHz */
#define FLASH_ACR_LATENCY_WS1 1UL /* 24 MHz < SYSCLK <= 48 MHz */
#define FLASH_ACR_LATENCY_WS2 2UL /* 48 MHz < SYSCLK <= 72 MHz */

#define FLASH_ACR_PRFTBE_POS 4U
#define FLASH_ACR_PRFTBE_MSK (1UL << FLASH_ACR_PRFTBE_POS)
#define FLASH_ACR_PRFTBS_POS 5U /* r */
#define FLASH_ACR_PRFTBS_MSK (1UL << FLASH_ACR_PRFTBS_POS)

/* FLASH_KEYR (PM0075 §3.2), write-only. Write KEY1 then KEY2 to unlock FLASH_CR; any other
 * sequence raises a bus error and locks FLASH_CR until the next reset (PM0075 §2.3.2). */

#define FLASH_KEYR_FKEYR_POS 0U
#define FLASH_KEYR_FKEYR_MSK (0xFFFFFFFFUL << FLASH_KEYR_FKEYR_POS)
#define FLASH_KEYR_KEY1      0x45670123UL
#define FLASH_KEYR_KEY2      0xCDEF89ABUL

/* FLASH_SR (PM0075 §3.4), reset value 0x0000 0000. PGERR, WRPRTERR and EOP are cleared by
 * writing 1. BSY rises one cycle after CR.STRT is set (ES096 §2.2.11). */

#define FLASH_SR_BSY_POS      0U /* r */
#define FLASH_SR_BSY_MSK      (1UL << FLASH_SR_BSY_POS)
#define FLASH_SR_PGERR_POS    2U
#define FLASH_SR_PGERR_MSK    (1UL << FLASH_SR_PGERR_POS)
#define FLASH_SR_WRPRTERR_POS 4U
#define FLASH_SR_WRPRTERR_MSK (1UL << FLASH_SR_WRPRTERR_POS)
#define FLASH_SR_EOP_POS      5U
#define FLASH_SR_EOP_MSK      (1UL << FLASH_SR_EOP_POS)

/* FLASH_CR (PM0075 §3.5), reset value 0x0000 0080. MER, OPTPG, OPTER, OPTWRE, ERRIE and EOPIE
 * are out of scope. */

#define FLASH_CR_PG_POS   0U
#define FLASH_CR_PG_MSK   (1UL << FLASH_CR_PG_POS)
#define FLASH_CR_PER_POS  1U
#define FLASH_CR_PER_MSK  (1UL << FLASH_CR_PER_POS)
#define FLASH_CR_STRT_POS 6U
#define FLASH_CR_STRT_MSK (1UL << FLASH_CR_STRT_POS)
#define FLASH_CR_LOCK_POS 7U /* write 1 only; cleared by hardware on a correct key sequence */
#define FLASH_CR_LOCK_MSK (1UL << FLASH_CR_LOCK_POS)

/* FLASH_AR (PM0075 §3.6), reset value 0x0000 0000, write-only. Any address inside the page to
 * erase. Blocked while SR.BSY is set. */

#define FLASH_AR_FAR_POS 0U
#define FLASH_AR_FAR_MSK (0xFFFFFFFFUL << FLASH_AR_FAR_POS)

/* FLASH_OBR (PM0075 §3.7), read-only, loaded from the option bytes at reset.
 * nRST_STOP (bit 3) and nRST_STDBY (bit 4) are low power, out of scope. */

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

/* FLASH_WRPR (PM0075 §3.8), read-only, reset value 0xFFFF FFFF. One bit per 4 pages,
 * 0 = write-protected. The C8T6 (64 pages) uses bits 15:0. */

#define FLASH_WRPR_WRP_POS 0U
#define FLASH_WRPR_WRP_MSK (0xFFFFFFFFUL << FLASH_WRPR_WRP_POS)

#endif /* CHIP_FLASH_REGS_H */
