/* chip/stm32f103/src/rcc.c */

#include <stdbool.h>
#include <stdint.h>

#include "arch/reg.h"
#include "chip/peripheral_id.h"
#include "chip/rcc.h"
#include "chip/rcc_regs.h"
#include "lib/err.h"

/* Polling bound for ready flags. HSE start-up is about 2 ms (DS5319); this count lasts well over
 * 100 ms even at the 8 MHz HSI clock that runs after reset. */
#define RCC_TIMEOUT 0x50000UL

typedef struct
{
    uint32_t on;
    uint32_t rdy;
} rcc_osc_bits_t;

static const rcc_osc_bits_t g_osc_bits[] = {
    [RCC_OSC_HSI] = {RCC_CR_HSION_MSK, RCC_CR_HSIRDY_MSK},
    [RCC_OSC_HSE] = {RCC_CR_HSEON_MSK, RCC_CR_HSERDY_MSK},
    [RCC_OSC_PLL] = {RCC_CR_PLLON_MSK, RCC_CR_PLLRDY_MSK},
};

static volatile uint32_t *rcc_get_enr(uint32_t bus)
{
    if (bus == BUS_AHB)
    {
        return &RCC->AHBENR;
    }
    if (bus == BUS_APB1)
    {
        return &RCC->APB1ENR;
    }
    return &RCC->APB2ENR;
}

static int rcc_wait_flag(const volatile uint32_t *reg, uint32_t mask, uint32_t value)
{
    for (uint32_t i = 0; i < RCC_TIMEOUT; i++)
    {
        if ((reg_read32(reg) & mask) == value)
        {
            return 0;
        }
    }
    return -ERR_TIMEOUT;
}

static uint32_t rcc_get_cfgr_field(uint32_t msk, uint32_t pos)
{
    return (reg_read32(&RCC->CFGR) & msk) >> pos;
}

static void rcc_set_cfgr_field(uint32_t msk, uint32_t pos, uint32_t value)
{
    BSP_ASSERT(value <= (msk >> pos));

    reg_modify32(&RCC->CFGR, msk, value << pos);
}

/* Peripheral clock and reset */

void rcc_enable(uint32_t id)
{
    BSP_ASSERT(RCC_ID_BUS(id) <= BUS_APB2);

    volatile uint32_t *enr = rcc_get_enr(RCC_ID_BUS(id));

    reg_set_bits32(enr, 1UL << RCC_ID_BIT(id));
    /* Read back so the enable has reached the peripheral before its registers are touched. */
    (void)reg_read32(enr);
}

void rcc_disable(uint32_t id)
{
    BSP_ASSERT(RCC_ID_BUS(id) <= BUS_APB2);

    reg_clear_bits32(rcc_get_enr(RCC_ID_BUS(id)), 1UL << RCC_ID_BIT(id));
}

int rcc_reset(uint32_t id)
{
    uint32_t bus = RCC_ID_BUS(id);

    BSP_ASSERT(bus <= BUS_APB2);

    if (bus == BUS_AHB)
    {
        return -ERR_NOSYS;
    }

    volatile uint32_t *rstr = (bus == BUS_APB1) ? &RCC->APB1RSTR : &RCC->APB2RSTR;
    uint32_t bit            = 1UL << RCC_ID_BIT(id);

    reg_set_bits32(rstr, bit);
    reg_clear_bits32(rstr, bit);
    return 0;
}

/* Oscillators */

int rcc_enable_osc(rcc_osc_t osc)
{
    BSP_ASSERT(osc <= RCC_OSC_PLL);

    reg_set_bits32(&RCC->CR, g_osc_bits[osc].on);
    return rcc_wait_flag(&RCC->CR, g_osc_bits[osc].rdy, g_osc_bits[osc].rdy);
}

void rcc_disable_osc(rcc_osc_t osc)
{
    BSP_ASSERT(osc <= RCC_OSC_PLL);

    /* Ignored by hardware while the oscillator drives SYSCLK, directly or through the PLL. */
    reg_clear_bits32(&RCC->CR, g_osc_bits[osc].on);
}

bool rcc_get_osc_ready(rcc_osc_t osc)
{
    BSP_ASSERT(osc <= RCC_OSC_PLL);

    return (reg_read32(&RCC->CR) & g_osc_bits[osc].rdy) != 0U;
}

int rcc_set_hse_bypass(bool bypass)
{
    if ((reg_read32(&RCC->CR) & RCC_CR_HSEON_MSK) != 0U)
    {
        return -ERR_BUSY;
    }

    if (bypass)
    {
        reg_set_bits32(&RCC->CR, RCC_CR_HSEBYP_MSK);
    }
    else
    {
        reg_clear_bits32(&RCC->CR, RCC_CR_HSEBYP_MSK);
    }
    return 0;
}

void rcc_set_hsitrim(uint32_t hsitrim)
{
    BSP_ASSERT(hsitrim <= (RCC_CR_HSITRIM_MSK >> RCC_CR_HSITRIM_POS));

    reg_modify32(&RCC->CR, RCC_CR_HSITRIM_MSK, hsitrim << RCC_CR_HSITRIM_POS);
}

uint32_t rcc_get_hsical(void)
{
    return (reg_read32(&RCC->CR) & RCC_CR_HSICAL_MSK) >> RCC_CR_HSICAL_POS;
}

/* PLL */

int rcc_config_pll(uint32_t pllsrc, uint32_t pllxtpre, uint32_t pllmul)
{
    BSP_ASSERT(pllsrc <= RCC_CFGR_PLLSRC_HSE);
    BSP_ASSERT(pllxtpre <= RCC_CFGR_PLLXTPRE_DIV2);
    BSP_ASSERT(pllmul <= RCC_CFGR_PLLMUL_MUL16);

    if ((reg_read32(&RCC->CR) & RCC_CR_PLLON_MSK) != 0U)
    {
        return -ERR_BUSY;
    }

    reg_modify32(&RCC->CFGR, RCC_CFGR_PLLSRC_MSK | RCC_CFGR_PLLXTPRE_MSK | RCC_CFGR_PLLMUL_MSK,
                 (pllsrc << RCC_CFGR_PLLSRC_POS) | (pllxtpre << RCC_CFGR_PLLXTPRE_POS) |
                     (pllmul << RCC_CFGR_PLLMUL_POS));
    return 0;
}

uint32_t rcc_get_pllsrc(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_PLLSRC_MSK, RCC_CFGR_PLLSRC_POS);
}

uint32_t rcc_get_pllxtpre(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_PLLXTPRE_MSK, RCC_CFGR_PLLXTPRE_POS);
}

uint32_t rcc_get_pllmul(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_PLLMUL_MSK, RCC_CFGR_PLLMUL_POS);
}

/* System clock switch */

int rcc_set_sw(uint32_t sw)
{
    BSP_ASSERT(sw <= RCC_CFGR_SW_PLL); /* 0b11 is "not allowed" */

    rcc_set_cfgr_field(RCC_CFGR_SW_MSK, RCC_CFGR_SW_POS, sw);
    return rcc_wait_flag(&RCC->CFGR, RCC_CFGR_SWS_MSK, sw << RCC_CFGR_SWS_POS);
}

uint32_t rcc_get_sws(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_SWS_MSK, RCC_CFGR_SWS_POS);
}

/* Prescalers */

void rcc_set_hpre(uint32_t hpre)
{
    rcc_set_cfgr_field(RCC_CFGR_HPRE_MSK, RCC_CFGR_HPRE_POS, hpre);
}

void rcc_set_ppre1(uint32_t ppre1)
{
    rcc_set_cfgr_field(RCC_CFGR_PPRE1_MSK, RCC_CFGR_PPRE1_POS, ppre1);
}

void rcc_set_ppre2(uint32_t ppre2)
{
    rcc_set_cfgr_field(RCC_CFGR_PPRE2_MSK, RCC_CFGR_PPRE2_POS, ppre2);
}

void rcc_set_adcpre(uint32_t adcpre)
{
    rcc_set_cfgr_field(RCC_CFGR_ADCPRE_MSK, RCC_CFGR_ADCPRE_POS, adcpre);
}

int rcc_set_usbpre(uint32_t usbpre)
{
    if ((reg_read32(&RCC->APB1ENR) & RCC_APB1ENR_USBEN_MSK) != 0U)
    {
        return -ERR_BUSY;
    }

    rcc_set_cfgr_field(RCC_CFGR_USBPRE_MSK, RCC_CFGR_USBPRE_POS, usbpre);
    return 0;
}

uint32_t rcc_get_hpre(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_HPRE_MSK, RCC_CFGR_HPRE_POS);
}

uint32_t rcc_get_ppre1(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_PPRE1_MSK, RCC_CFGR_PPRE1_POS);
}

uint32_t rcc_get_ppre2(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_PPRE2_MSK, RCC_CFGR_PPRE2_POS);
}

uint32_t rcc_get_adcpre(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_ADCPRE_MSK, RCC_CFGR_ADCPRE_POS);
}

uint32_t rcc_get_usbpre(void)
{
    return rcc_get_cfgr_field(RCC_CFGR_USBPRE_MSK, RCC_CFGR_USBPRE_POS);
}
