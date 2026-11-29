/* arch/arm/cortex-m3/src/irq.c */

#include <stddef.h>
#include <stdint.h>

#include "arch/irq.h"
#include "arch/reg.h"
#include "arch/hardware/scb_regs.h"
#include "chip/chip.h"
#include "lib/err.h"

#define IRQ_VALID(irq) (((irq) >= 0) && ((uint32_t)(irq) < CHIP_NIRQS))

typedef struct
{
    irq_handler_t handler;
    void *arg;
} irq_entry_t;

static irq_entry_t g_irq_table[CHIP_NIRQS];

static void irq_unhandled(int irq)
{
    (void)irq;

    for (;;)
    {
    }
}

void irq_init(void)
{
    for (uint32_t i = 0; i < CHIP_NIRQS; i++)
    {
        g_irq_table[i].handler = NULL;
        g_irq_table[i].arg     = NULL;
    }
}

int irq_attach(int irq, irq_handler_t handler, void *arg)
{
    BSP_ASSERT(IRQ_VALID(irq));
    BSP_ASSERT(handler != NULL);

    if (g_irq_table[irq].handler != NULL)
    {
        return -ERR_BUSY;
    }

    g_irq_table[irq].arg     = arg;
    g_irq_table[irq].handler = handler;
    return 0;
}

void irq_detach(int irq)
{
    BSP_ASSERT(IRQ_VALID(irq));

    g_irq_table[irq].handler = NULL;
    g_irq_table[irq].arg     = NULL;
}

__attribute__((weak)) void irq_enter_hook(void)
{
}

__attribute__((weak)) void irq_exit_hook(void)
{
}

void irq_common_handler(void)
{
    int irq = (int)(reg_read32(&SCB->ICSR) & SCB_ICSR_VECTACTIVE_MSK) - 16;

    irq_enter_hook();

    if ((irq < 0) || (g_irq_table[irq].handler == NULL))
    {
        irq_unhandled(irq);
    }

    g_irq_table[irq].handler(irq, g_irq_table[irq].arg);

    irq_exit_hook();
}
