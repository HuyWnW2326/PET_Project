/* arch/arm/cortex-m3/include/arch/scb.h */

#ifndef ARCH_SCB_H
#define ARCH_SCB_H

#include <stdint.h>

#include "arch/scb_regs.h"

typedef enum
{
    SCB_EXC_MEMMANAGE  = 4,
    SCB_EXC_BUSFAULT   = 5,
    SCB_EXC_USAGEFAULT = 6,
    SCB_EXC_SVCALL     = 11,
    SCB_EXC_DEBUGMON   = 12,
    SCB_EXC_PENDSV     = 14,
    SCB_EXC_SYSTICK    = 15
} scb_exc_t;

uint32_t scb_get_cpuid(void);
uint32_t scb_get_vtor(void);
void scb_set_vtor(uint32_t addr);
uint32_t scb_get_priority_grouping(void);
void scb_set_priority_grouping(uint32_t grouping);
uint32_t scb_get_vectactive(void);
void scb_set_pendsv(void);
void scb_clear_pendsv(void);
void scb_set_pendst(void);
void scb_clear_pendst(void);
void scb_set_exception_priority(scb_exc_t exc, uint8_t priority);
uint8_t scb_get_exception_priority(scb_exc_t exc);
void scb_enable_fault(uint32_t mask);
void scb_disable_fault(uint32_t mask);
void scb_enable_ccr(uint32_t mask);
void scb_disable_ccr(uint32_t mask);

#endif /* ARCH_SCB_H */