/* app/blinky/main.c */

#include <stdint.h>

#include "arch/irq.h"
#include "arch/nvic.h"
#include "arch/systick.h"
#include "chip/afio.h"
#include "chip/clock.h"
#include "chip/exti.h"
#include "chip/gpio.h"
#include "lib/err.h"

#define BLINKY_LED                                                                     \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_SET | \
     GPIO_CFG_PORTC | GPIO_CFG_PIN13)
#define BLINKY_TICK_HZ 1000U
#define BLINKY_HALF_MS 500U

int main(void)
{
    uint32_t ms = 0U;
    int ret;

    /* On failure the chip stays on HSI 8 MHz; the SysTick reload follows the real clock. */
    (void)clock_init();
    afio_init();
    nvic_init();
    irq_init();
    exti_init();

    gpio_config(BLINKY_LED);

    ret = systick_init(clock_get_hclk(), BLINKY_TICK_HZ);
    BSP_ASSERT(ret == 0);
    (void)ret;
    systick_enable();

    for (;;)
    {
        if (systick_get_flag())
        {
            ms++;
            if (ms >= BLINKY_HALF_MS)
            {
                ms = 0U;
                gpio_toggle(BLINKY_LED);
            }
        }
    }
}
