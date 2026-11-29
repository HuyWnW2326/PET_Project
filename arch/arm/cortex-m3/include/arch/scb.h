/* arch/arm/cortex-m3/include/arch/scb.h */

#ifndef ARCH_SCB_H
#define ARCH_SCB_H

#include <stdint.h>

#include "arch/hardware/scb_regs.h"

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

/* Vector table address; addr must be aligned to SCB_VTOR_TBLOFF_MSK. */
uint32_t scb_get_vtor(void);
void scb_set_vtor(uint32_t addr);

/* Priority grouping (AIRCR PRIGROUP); the write supplies the VECTKEY itself. */
uint32_t scb_get_priority_grouping(void);
void scb_set_priority_grouping(uint32_t grouping);

/* Number of the active exception (ICSR VECTACTIVE): 0 in thread mode, 16 + n for IRQ n. */
uint32_t scb_get_vectactive(void);

/* Pend or un-pend PendSV and SysTick (ICSR). */
void scb_set_pendsv(void);
void scb_clear_pendsv(void);
void scb_set_pendst(void);
void scb_clear_pendst(void);

/* priority: the raw register byte, as for nvic_set_priority(). */
void scb_set_exception_priority(scb_exc_t exc, uint8_t priority);
uint8_t scb_get_exception_priority(scb_exc_t exc);

/* mask: SCB_SHCSR_MEMFAULTENA_MSK, SCB_SHCSR_BUSFAULTENA_MSK, SCB_SHCSR_USGFAULTENA_MSK. */
void scb_enable_fault(uint32_t mask);
void scb_disable_fault(uint32_t mask);

/* mask: SCB_CCR_*_MSK. */
void scb_enable_ccr(uint32_t mask);
void scb_disable_ccr(uint32_t mask);

#endif /* ARCH_SCB_H */