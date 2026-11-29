/* arch/arm/cortex-m3/src/scb.c */

#include <stdint.h>

#include "arch/reg.h"
#include "arch/scb.h"
#include "arch/hardware/scb_regs.h"
#include "chip/chip.h"
#include "lib/err.h"

#define SCB_PRIO_VALID(prio) (((prio) & ((1U << (8U - CHIP_NVIC_PRIO_BITS)) - 1U)) == 0U)

uint32_t scb_get_cpuid(void)
{
    return reg_read32(&SCB->CPUID);
}

uint32_t scb_get_vtor(void)
{
    return reg_read32(&SCB->VTOR);
}

void scb_set_vtor(uint32_t addr)
{
    BSP_ASSERT((addr & ~SCB_VTOR_TBLOFF_MSK) == 0U);

    reg_write32(&SCB->VTOR, addr & SCB_VTOR_TBLOFF_MSK);
}

uint32_t scb_get_priority_grouping(void)
{
    return (reg_read32(&SCB->AIRCR) & SCB_AIRCR_PRIGROUP_MSK) >> SCB_AIRCR_PRIGROUP_POS;
}

void scb_set_priority_grouping(uint32_t grouping)
{
    uint32_t value = reg_read32(&SCB->AIRCR);

    value &= ~(SCB_AIRCR_VECTKEY_MSK | SCB_AIRCR_PRIGROUP_MSK);
    value |= (SCB_AIRCR_VECTKEY_VALUE << SCB_AIRCR_VECTKEY_POS) |
             ((grouping << SCB_AIRCR_PRIGROUP_POS) & SCB_AIRCR_PRIGROUP_MSK);
    reg_write32(&SCB->AIRCR, value);
}

uint32_t scb_get_vectactive(void)
{
    return (reg_read32(&SCB->ICSR) & SCB_ICSR_VECTACTIVE_MSK) >> SCB_ICSR_VECTACTIVE_POS;
}

void scb_set_pendsv(void)
{
    reg_write32(&SCB->ICSR, SCB_ICSR_PENDSVSET_MSK);
}

void scb_clear_pendsv(void)
{
    reg_write32(&SCB->ICSR, SCB_ICSR_PENDSVCLR_MSK);
}

void scb_set_pendst(void)
{
    reg_write32(&SCB->ICSR, SCB_ICSR_PENDSTSET_MSK);
}

void scb_clear_pendst(void)
{
    reg_write32(&SCB->ICSR, SCB_ICSR_PENDSTCLR_MSK);
}

void scb_set_exception_priority(scb_exc_t exc, uint8_t priority)
{
    BSP_ASSERT(SCB_PRIO_VALID(priority));

    reg_write8(&SCB->SHPR[exc - 4], priority);
}

uint8_t scb_get_exception_priority(scb_exc_t exc)
{
    return reg_read8(&SCB->SHPR[exc - 4]);
}

void scb_enable_fault(uint32_t mask)
{
    reg_set_bits32(&SCB->SHCSR, mask);
}

void scb_disable_fault(uint32_t mask)
{
    reg_clear_bits32(&SCB->SHCSR, mask);
}

void scb_enable_ccr(uint32_t mask)
{
    reg_set_bits32(&SCB->CCR, mask);
}

void scb_disable_ccr(uint32_t mask)
{
    reg_clear_bits32(&SCB->CCR, mask);
}