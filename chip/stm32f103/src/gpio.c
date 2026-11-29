/* chip/stm32f103/src/gpio.c */

#include <stdbool.h>
#include <stdint.h>

#include "arch/reg.h"
#include "chip/afio.h"
#include "chip/exti.h"
#include "chip/gpio.h"
#include "chip/gpio_regs.h"
#include "chip/peripheral_id.h"
#include "chip/rcc.h"
#include "lib/err.h"

#define GPIO_CFG_VALID_MSK 0xFBFFUL /* bit 10 and bits 31..16 must be 0 */

#define GPIO_NPORTS 4U /* A..D on the C8T6 */

static gpio_regs_t *const g_gpio_ports[GPIO_NPORTS] = {GPIOA, GPIOB, GPIOC, GPIOD};
static const uint32_t g_gpio_rcc_ids[GPIO_NPORTS]   = {RCC_GPIOA, RCC_GPIOB, RCC_GPIOC, RCC_GPIOD};

static uint32_t gpio_get_port(uint32_t cfgset)
{
    uint32_t port = (cfgset & GPIO_CFG_PORT_MSK) >> GPIO_CFG_PORT_POS;

    BSP_ASSERT(port < GPIO_NPORTS);
    return port;
}

static gpio_regs_t *gpio_get_regs(uint32_t cfgset)
{
    return g_gpio_ports[gpio_get_port(cfgset)];
}

static uint32_t gpio_get_bit(uint32_t cfgset)
{
    return 1UL << (cfgset & GPIO_CFG_PIN_MSK);
}

/* Write MODE (bits 1:0) and CNF (bits 3:2) of one pin; pins 0..7 live in CRL, 8..15 in CRH. */
static void gpio_set_modecnf(gpio_regs_t *regs, uint32_t cfgset, uint32_t modecnf)
{
    uint32_t pin          = cfgset & GPIO_CFG_PIN_MSK;
    volatile uint32_t *cr = (pin < 8U) ? &regs->CRL : &regs->CRH;
    uint32_t shift        = (pin & 7U) * 4U;

    reg_modify32(cr, 0xFUL << shift, modecnf << shift);
}

void gpio_config(uint32_t cfgset)
{
    bool input    = (cfgset & GPIO_CFG_INPUT) != 0U;
    uint32_t mode = (cfgset & GPIO_CFG_MODE_MSK) >> GPIO_CFG_MODE_POS;
    uint32_t cnf  = (cfgset & GPIO_CFG_CNF_MSK) >> GPIO_CFG_CNF_POS;
    bool exti     = (cfgset & GPIO_CFG_EXTI_BOTH) != 0U;

    BSP_ASSERT((cfgset & ~GPIO_CFG_VALID_MSK) == 0U);
    /* Analog input: the Schmitt trigger is off, EXTI would never see an edge. */
    BSP_ASSERT(!exti || (input && (cnf != GPIO_CRL_CNF_IN_ANALOG)));
    if (input)
    {
        BSP_ASSERT(mode == GPIO_CRL_MODE_INPUT);
        BSP_ASSERT(cnf != 3U); /* reserved in input mode */
    }
    else
    {
        BSP_ASSERT(mode != GPIO_CRL_MODE_INPUT);
    }

    uint32_t port     = gpio_get_port(cfgset);
    gpio_regs_t *regs = g_gpio_ports[port];

    rcc_enable(g_gpio_rcc_ids[port]);

    /* ODR before the mode, so a new output never shows the previous level. */
    gpio_write(cfgset, (cfgset & GPIO_CFG_OUTPUT_SET) != 0U);
    gpio_set_modecnf(regs, cfgset, (cnf << 2) | mode);

    /* The PORT field uses the same encoding as AFIO_EXTICR1_EXTI_*. */
    if (exti)
    {
        exti_config(cfgset & GPIO_CFG_PIN_MSK, port, (cfgset & GPIO_CFG_EXTI_RISING) != 0U,
                    (cfgset & GPIO_CFG_EXTI_FALLING) != 0U);
    }
}

void gpio_deinit(uint32_t cfgset)
{
    uint32_t port     = gpio_get_port(cfgset);
    uint32_t pin      = cfgset & GPIO_CFG_PIN_MSK;
    gpio_regs_t *regs = g_gpio_ports[port];

    /* Mode first, so the pin stops driving before its ODR bit changes. */
    gpio_set_modecnf(regs, cfgset, (GPIO_CRL_CNF_IN_FLOATING << 2) | GPIO_CRL_MODE_INPUT);
    reg_write32(&regs->BRR, gpio_get_bit(cfgset));

    /* Release the EXTI line only if it is routed to this port. */
    if (afio_get_exti(pin) == port)
    {
        exti_config(pin, port, false, false);
    }
}

void gpio_write(uint32_t cfgset, bool level)
{
    gpio_regs_t *regs = gpio_get_regs(cfgset);
    uint32_t bit      = gpio_get_bit(cfgset);

    reg_write32(&regs->BSRR, level ? bit : (bit << 16));
}

bool gpio_read(uint32_t cfgset)
{
    return (reg_read32(&gpio_get_regs(cfgset)->IDR) & gpio_get_bit(cfgset)) != 0U;
}

void gpio_toggle(uint32_t cfgset)
{
    gpio_regs_t *regs = gpio_get_regs(cfgset);
    uint32_t bit      = gpio_get_bit(cfgset);

    reg_write32(&regs->BSRR, ((reg_read32(&regs->ODR) & bit) != 0U) ? (bit << 16) : bit);
}
