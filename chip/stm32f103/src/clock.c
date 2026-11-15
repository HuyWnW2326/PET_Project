/* chip/stm32f103/src/clock.c */

#include <stdint.h>

#include "chip/clock.h"
#include "chip/flash.h"
#include "chip/rcc.h"
#include "lib/err.h"

#define CLOCK_HSI_HZ 8000000UL /* 8 MHz internal RC */

/* Build-time derivation of every divider from config.h (RM0008 §7.2, PM0075 §3.1). */

#if (CONFIG_HSE_FREQ_HZ < 4000000UL) || (CONFIG_HSE_FREQ_HZ > 16000000UL)
#error "CONFIG_HSE_FREQ_HZ must be 4..16 MHz (RM0008 §7.2.1)"
#endif

#if CONFIG_SYSCLK_HZ > 72000000UL
#error "CONFIG_SYSCLK_HZ must not exceed 72 MHz"
#endif

#if (CONFIG_SYSCLK_HZ % CONFIG_HSE_FREQ_HZ) != 0
#error "CONFIG_SYSCLK_HZ must be a multiple of CONFIG_HSE_FREQ_HZ"
#endif

#define CLOCK_PLLMUL (CONFIG_SYSCLK_HZ / CONFIG_HSE_FREQ_HZ)

#if CLOCK_PLLMUL == 1
#define CLOCK_USE_PLL 0 /* SYSCLK = HSE */
#elif CLOCK_PLLMUL <= 16
#define CLOCK_USE_PLL 1
#else
#error "CONFIG_SYSCLK_HZ / CONFIG_HSE_FREQ_HZ must be 1 or 2..16"
#endif

/* HCLK = PCLK2 = SYSCLK; only APB1 (max 36 MHz) and the ADC (max 14 MHz) are divided. */
#if CONFIG_SYSCLK_HZ <= 36000000UL
#define CLOCK_PPRE1 RCC_CFGR_PPRE1_DIV1
#else
#define CLOCK_PPRE1 RCC_CFGR_PPRE1_DIV2
#endif

#if CONFIG_SYSCLK_HZ <= 28000000UL
#define CLOCK_ADCPRE RCC_CFGR_ADCPRE_DIV2
#elif CONFIG_SYSCLK_HZ <= 56000000UL
#define CLOCK_ADCPRE RCC_CFGR_ADCPRE_DIV4
#else
#define CLOCK_ADCPRE RCC_CFGR_ADCPRE_DIV6
#endif

/* USB needs 48 MHz: PLL 72 MHz / 1.5 or PLL 48 MHz / 1. Any other SYSCLK leaves USB unusable. */
#if CONFIG_SYSCLK_HZ == 48000000UL
#define CLOCK_USBPRE RCC_CFGR_USBPRE_DIV1
#else
#define CLOCK_USBPRE RCC_CFGR_USBPRE_DIV1_5
#endif

#if CONFIG_SYSCLK_HZ <= 24000000UL
#define CLOCK_LATENCY FLASH_ACR_LATENCY_WS0
#elif CONFIG_SYSCLK_HZ <= 48000000UL
#define CLOCK_LATENCY FLASH_ACR_LATENCY_WS1
#else
#define CLOCK_LATENCY FLASH_ACR_LATENCY_WS2
#endif

/* Register field value -> shift or divider. HPRE has no /32 step. */
static const uint8_t g_hpre_shift[16] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9};
static const uint8_t g_ppre_shift[8]  = {0, 0, 0, 0, 1, 2, 3, 4};
static const uint8_t g_adcpre_div[4]  = {2, 4, 6, 8};

static uint32_t clock_get_pllclk(void)
{
    uint32_t in;

    if (rcc_get_pllsrc() == RCC_CFGR_PLLSRC_HSI_DIV2)
    {
        in = CLOCK_HSI_HZ / 2U;
    }
    else
    {
        in = CONFIG_HSE_FREQ_HZ;
        if (rcc_get_pllxtpre() == RCC_CFGR_PLLXTPRE_DIV2)
        {
            in /= 2U;
        }
    }

    uint32_t mul = rcc_get_pllmul() + 2U;

    if (mul > 16U)
    {
        mul = 16U; /* field value 0b1111 is also x16 */
    }
    return in * mul;
}

int clock_init(void)
{
    BSP_ASSERT(rcc_get_sws() == RCC_CFGR_SWS_HSI); /* only valid from the reset state */

    int ret = rcc_enable_osc(RCC_OSC_HSE);

    if (ret != 0)
    {
        return ret;
    }

    /* Prefetch may be switched only while SYSCLK <= 24 MHz, i.e. now, on HSI. */
    flash_enable_prefetch();
    /* Wait states before SYSCLK goes up; dividers before the PLL so APB1 never exceeds 36 MHz. */
    flash_set_latency(CLOCK_LATENCY);
    rcc_set_hpre(RCC_CFGR_HPRE_DIV1);
    rcc_set_ppre1(CLOCK_PPRE1);
    rcc_set_ppre2(RCC_CFGR_PPRE2_DIV1);
    rcc_set_adcpre(CLOCK_ADCPRE);

#if !CLOCK_USE_PLL
    return rcc_set_sw(RCC_CFGR_SW_HSE);
#else
    ret = rcc_config_pll(RCC_CFGR_PLLSRC_HSE, RCC_CFGR_PLLXTPRE_DIV1, CLOCK_PLLMUL - 2U);
    if (ret != 0)
    {
        return ret;
    }

    ret = rcc_set_usbpre(CLOCK_USBPRE);
    if (ret != 0)
    {
        return ret;
    }

    ret = rcc_enable_osc(RCC_OSC_PLL);
    if (ret != 0)
    {
        return ret;
    }

    /* HSI stays on: the Flash program/erase controller always runs on it (RM0008 §7.2). */
    return rcc_set_sw(RCC_CFGR_SW_PLL);
#endif
}

uint32_t clock_get_sysclk(void)
{
    uint32_t sws = rcc_get_sws();

    if (sws == RCC_CFGR_SWS_HSE)
    {
        return CONFIG_HSE_FREQ_HZ;
    }
    if (sws == RCC_CFGR_SWS_PLL)
    {
        return clock_get_pllclk();
    }
    return CLOCK_HSI_HZ;
}

uint32_t clock_get_hclk(void)
{
    return clock_get_sysclk() >> g_hpre_shift[rcc_get_hpre()];
}

uint32_t clock_get_pclk1(void)
{
    return clock_get_hclk() >> g_ppre_shift[rcc_get_ppre1()];
}

uint32_t clock_get_pclk2(void)
{
    return clock_get_hclk() >> g_ppre_shift[rcc_get_ppre2()];
}

uint32_t clock_get_timclk1(void)
{
    uint32_t pclk1 = clock_get_pclk1();

    return (g_ppre_shift[rcc_get_ppre1()] == 0U) ? pclk1 : pclk1 * 2U;
}

uint32_t clock_get_timclk2(void)
{
    uint32_t pclk2 = clock_get_pclk2();

    return (g_ppre_shift[rcc_get_ppre2()] == 0U) ? pclk2 : pclk2 * 2U;
}

uint32_t clock_get_adcclk(void)
{
    return clock_get_pclk2() / g_adcpre_div[rcc_get_adcpre()];
}

uint32_t clock_get_usbclk(void)
{
    if (!rcc_get_osc_ready(RCC_OSC_PLL))
    {
        return 0U; /* the USB clock is derived from the PLL only */
    }

    uint32_t pllclk = clock_get_pllclk();

    return (rcc_get_usbpre() == RCC_CFGR_USBPRE_DIV1) ? pllclk : (pllclk * 2U) / 3U;
}
