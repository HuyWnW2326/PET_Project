/* arch/arm/cortex-m3/src/systick.c */

#include <stdbool.h>
#include <stdint.h>

#include "arch/reg.h"
#include "arch/systick.h"
#include "arch/systick_regs.h"
#include "lib/err.h"

static volatile uint32_t g_systick_ticks;

int systick_init(uint32_t cpu_hz, uint32_t tick_hz)
{
    if (tick_hz == 0U)
    {
        return -ERR_INVAL;
    }

    uint32_t cycles = cpu_hz / tick_hz;

    if ((cycles == 0U) || ((cycles - 1U) > SYSTICK_LOAD_RELOAD_MSK))
    {
        return -ERR_INVAL;
    }

    reg_write32(&SYSTICK->CTRL, SYSTICK_CTRL_CLKSOURCE_MSK);
    reg_write32(&SYSTICK->LOAD, cycles - 1U);
    reg_write32(&SYSTICK->VAL, 0U);
    g_systick_ticks = 0U;
    return 0;
}

void systick_enable(void)
{
    reg_set_bits32(&SYSTICK->CTRL, SYSTICK_CTRL_ENABLE_MSK);
}

void systick_disable(void)
{
    reg_clear_bits32(&SYSTICK->CTRL, SYSTICK_CTRL_ENABLE_MSK);
}

void systick_enable_irq(void)
{
    reg_set_bits32(&SYSTICK->CTRL, SYSTICK_CTRL_TICKINT_MSK);
}

void systick_disable_irq(void)
{
    reg_clear_bits32(&SYSTICK->CTRL, SYSTICK_CTRL_TICKINT_MSK);
}

uint32_t systick_get_value(void)
{
    return reg_read32(&SYSTICK->VAL);
}

uint32_t systick_get_reload(void)
{
    return reg_read32(&SYSTICK->LOAD);
}

void systick_clear_value(void)
{
    reg_write32(&SYSTICK->VAL, 0U);
}

bool systick_get_flag(void)
{
    return (reg_read32(&SYSTICK->CTRL) & SYSTICK_CTRL_COUNTFLAG_MSK) != 0U;
}

uint32_t systick_get_calib(void)
{
    return reg_read32(&SYSTICK->CALIB);
}

uint32_t systick_get_ticks(void)
{
    return g_systick_ticks;
}

__attribute__((weak)) void SysTick_Handler(void)
{
    g_systick_ticks++;
}