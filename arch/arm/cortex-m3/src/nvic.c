/* arch/arm/cortex-m3/src/nvic.c */

#include <stdbool.h>
#include <stdint.h>

#include "arch/nvic.h"
#include "arch/hardware/nvic_regs.h"
#include "arch/reg.h"
#include "chip/chip.h"
#include "lib/err.h"

#define NVIC_NWORDS           ((CHIP_NIRQS + 31U) / 32U)
#define NVIC_VALID(irq)       (((irq) >= 0) && ((uint32_t)(irq) < CHIP_NIRQS))
#define NVIC_PRIO_VALID(prio) (((prio) & ((1U << (8U - CHIP_NVIC_PRIO_BITS)) - 1U)) == 0U)

void nvic_init(void)
{
    for (uint32_t i = 0; i < NVIC_NWORDS; i++)
    {
        reg_write32(&NVIC->ICER[i], 0xFFFFFFFFUL);
        reg_write32(&NVIC->ICPR[i], 0xFFFFFFFFUL);
    }
}

void nvic_enable_irq(int irq)
{
    BSP_ASSERT(NVIC_VALID(irq));

    reg_write32(&NVIC->ISER[irq >> 5], 1UL << (irq & 31));
}

void nvic_disable_irq(int irq)
{
    BSP_ASSERT(NVIC_VALID(irq));

    reg_write32(&NVIC->ICER[irq >> 5], 1UL << (irq & 31));
}

void nvic_set_pending(int irq)
{
    BSP_ASSERT(NVIC_VALID(irq));

    reg_write32(&NVIC->ISPR[irq >> 5], 1UL << (irq & 31));
}

void nvic_clear_pending(int irq)
{
    BSP_ASSERT(NVIC_VALID(irq));

    reg_write32(&NVIC->ICPR[irq >> 5], 1UL << (irq & 31));
}

bool nvic_get_pending(int irq)
{
    BSP_ASSERT(NVIC_VALID(irq));

    return ((reg_read32(&NVIC->ISPR[irq >> 5]) >> (irq & 31)) & 1UL) != 0U;
}

bool nvic_get_active(int irq)
{
    BSP_ASSERT(NVIC_VALID(irq));

    return ((reg_read32(&NVIC->IABR[irq >> 5]) >> (irq & 31)) & 1UL) != 0U;
}

void nvic_set_priority(int irq, uint8_t priority)
{
    BSP_ASSERT(NVIC_VALID(irq));
    BSP_ASSERT(NVIC_PRIO_VALID(priority));

    reg_write8(&NVIC->IPR[irq], priority);
}

uint8_t nvic_get_priority(int irq)
{
    BSP_ASSERT(NVIC_VALID(irq));

    return reg_read8(&NVIC->IPR[irq]);
}
