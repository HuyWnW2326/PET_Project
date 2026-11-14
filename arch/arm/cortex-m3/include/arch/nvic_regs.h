/* arch/arm/cortex-m3/include/arch/nvic_regs.h */

#ifndef ARCH_NVIC_REGS_H
#define ARCH_NVIC_REGS_H

#include <stdint.h>

#define NVIC_BASE 0xE000E100UL

typedef struct
{
    volatile uint32_t ISER[8];
    uint32_t RESERVED0[24];
    volatile uint32_t ICER[8];
    uint32_t RESERVED1[24];
    volatile uint32_t ISPR[8];
    uint32_t RESERVED2[24];
    volatile uint32_t ICPR[8];
    uint32_t RESERVED3[24];
    volatile uint32_t IABR[8];
    uint32_t RESERVED4[56];
    volatile uint8_t IPR[240];
    uint32_t RESERVED5[644];
    volatile uint32_t STIR;
} nvic_regs_t;

#define NVIC ((nvic_regs_t *)NVIC_BASE)

#define NVIC_STIR_INTID_POS 0U
#define NVIC_STIR_INTID_MSK (0x1FFUL << NVIC_STIR_INTID_POS)

#endif /* ARCH_NVIC_REGS_H */
