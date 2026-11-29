/* chip/stm32f103/src/exti.c */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/irq.h"
#include "arch/nvic.h"
#include "arch/reg.h"
#include "chip/afio.h"
#include "chip/exti.h"
#include "chip/hardware/exti_regs.h"
#include "chip/irq.h"
#include "lib/err.h"

#define EXTI_NLINES    16U
#define EXTI_LINES_MSK 0xFFFFUL
#define EXTI_NIRQS     7U

typedef struct
{
    exti_cb_t cb;
    void *arg;
} exti_line_t;

static exti_line_t g_exti_lines[EXTI_NLINES];

static const int g_exti_irqs[EXTI_NIRQS] = {
    IRQ_EXTI0, IRQ_EXTI1, IRQ_EXTI2, IRQ_EXTI3, IRQ_EXTI4, IRQ_EXTI9_5, IRQ_EXTI15_10,
};

static uint32_t exti_get_bit(uint32_t line)
{
    BSP_ASSERT(line < EXTI_NLINES);
    return 1UL << line;
}

static int exti_isr(int irq, void *arg)
{
    uint32_t first;
    uint32_t last;

    (void)arg;

    if (irq == IRQ_EXTI9_5)
    {
        first = 5U;
        last  = 9U;
    }
    else if (irq == IRQ_EXTI15_10)
    {
        first = 10U;
        last  = 15U;
    }
    else
    {
        first = (uint32_t)(irq - IRQ_EXTI0);
        last  = first;
    }

    uint32_t pending = reg_read32(&EXTI->PR) & reg_read32(&EXTI->IMR);

    for (uint32_t line = first; line <= last; line++)
    {
        uint32_t bit = 1UL << line;

        if ((pending & bit) != 0U)
        {
            reg_write32(&EXTI->PR, bit);
            if (g_exti_lines[line].cb != NULL)
            {
                g_exti_lines[line].cb(line, g_exti_lines[line].arg);
            }
        }
    }
    return 0;
}

void exti_init(void)
{
    reg_write32(&EXTI->PR, EXTI_LINES_MSK);

    for (uint32_t i = 0; i < EXTI_NIRQS; i++)
    {
        int ret = irq_attach(g_exti_irqs[i], exti_isr, NULL);

        BSP_ASSERT(ret == 0);
        (void)ret;
        nvic_enable_irq(g_exti_irqs[i]);
    }
}

void exti_config(uint32_t line, uint32_t exti, bool rising, bool falling)
{
    uint32_t bit = exti_get_bit(line);
    bool in_use  = ((reg_read32(&EXTI->RTSR) | reg_read32(&EXTI->FTSR)) & bit) != 0U;

    BSP_ASSERT(!in_use || (afio_get_exti(line) == exti)); /* PA0 and PB0 share line 0 */
    (void)in_use;

    afio_set_exti(line, exti);
    reg_modify32(&EXTI->RTSR, bit, rising ? bit : 0U);
    reg_modify32(&EXTI->FTSR, bit, falling ? bit : 0U);
}

int exti_attach(uint32_t line, exti_cb_t cb, void *arg)
{
    uint32_t bit = exti_get_bit(line);

    BSP_ASSERT(cb != NULL);

    if (g_exti_lines[line].cb != NULL)
    {
        return -ERR_BUSY;
    }

    g_exti_lines[line].arg = arg;
    g_exti_lines[line].cb  = cb;
    reg_write32(&EXTI->PR, bit); /* drop an edge seen before the callback existed */
    reg_set_bits32(&EXTI->IMR, bit);
    return 0;
}

void exti_detach(uint32_t line)
{
    uint32_t bit = exti_get_bit(line);

    reg_clear_bits32(&EXTI->IMR, bit);
    reg_write32(&EXTI->PR, bit);
    g_exti_lines[line].cb  = NULL;
    g_exti_lines[line].arg = NULL;
}

void exti_set_pending(uint32_t line)
{
    reg_set_bits32(&EXTI->SWIER, exti_get_bit(line));
}
