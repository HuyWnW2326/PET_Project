/* arch/arm/cortex-m3/include/arch/hardware/nvic_regs.h */

#ifndef ARCH_HARDWARE_NVIC_REGS_H
#define ARCH_HARDWARE_NVIC_REGS_H

#include <stdint.h>

#define NVIC_BASE 0xE000E100UL

typedef struct
{
    volatile uint32_t ISER[8]; /* 0x000, write 1 to enable */
    uint32_t RESERVED0[24];    /* 0x020 */
    volatile uint32_t ICER[8]; /* 0x080, write 1 to disable */
    uint32_t RESERVED1[24];    /* 0x0A0 */
    volatile uint32_t ISPR[8]; /* 0x100, write 1 to set pending */
    uint32_t RESERVED2[24];    /* 0x120 */
    volatile uint32_t ICPR[8]; /* 0x180, write 1 to clear pending */
    uint32_t RESERVED3[24];    /* 0x1A0 */
    volatile uint32_t IABR[8]; /* 0x200, read-only */
    uint32_t RESERVED4[56];    /* 0x220 */
    volatile uint8_t IPR[240]; /* 0x300, byte access */
    uint32_t RESERVED5[644];   /* 0x3F0 */
    volatile uint32_t STIR;    /* 0xE00, write-only */
} nvic_regs_t;

#define NVIC ((nvic_regs_t *)NVIC_BASE)

/* NVIC_STIR */

#define NVIC_STIR_INTID_POS 0U
#define NVIC_STIR_INTID_MSK (0x1FFUL << NVIC_STIR_INTID_POS)

#endif /* ARCH_HARDWARE_NVIC_REGS_H */
