/* chip/stm32f103/src/usart.c */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/reg.h"
#include "chip/clock.h"
#include "chip/gpio.h"
#include "chip/hardware/usart_regs.h"
#include "chip/pinmap.h"
#include "chip/rcc.h"
#include "chip/usart.h"
#include "lib/err.h"

#define USART_NINST       3U
#define USART_FRAME_BITS  12U /* longest frame: start, 9 data, 2 stop */
#define USART_WAIT_FRAMES 4U
#define USART_BRR_MIN     16U /* USARTDIV >= 1 */
#define USART_BRR_MAX     0xFFFFUL
#define USART_SR_ERR_MSK  (USART_SR_ORE_MSK | USART_SR_NE_MSK | USART_SR_FE_MSK | USART_SR_PE_MSK)

typedef struct
{
    uint32_t timeout; /* loop bound; 0 until usart_config() */
    uint32_t data_msk;
    bool te;
    bool re;
} usart_state_t;

static usart_regs_t *const g_usart_ports[USART_NINST] = {USART1, USART2, USART3};
static const uint32_t g_usart_rcc_ids[USART_NINST]    = {RCC_USART1, RCC_USART2, RCC_USART3};
static const uint32_t g_usart_tx_pins[USART_NINST]    = {GPIO_USART1_TX, GPIO_USART2_TX,
                                                         GPIO_USART3_TX};
static const uint32_t g_usart_rx_pins[USART_NINST]    = {GPIO_USART1_RX, GPIO_USART2_RX,
                                                         GPIO_USART3_RX};

static usart_state_t g_usart_state[USART_NINST];

static usart_regs_t *usart_get_regs(usart_id_t id)
{
    BSP_ASSERT((uint32_t)id < USART_NINST);
    return g_usart_ports[id];
}

static int usart_wait_flag(usart_regs_t *regs, uint32_t flag, uint32_t timeout)
{
    for (uint32_t i = 0; i < timeout; i++)
    {
        if ((reg_read32(&regs->SR) & flag) != 0U)
        {
            return 0;
        }
    }
    return -ERR_TIMEOUT;
}

int usart_config(usart_id_t id, const usart_cfg_t *cfg)
{
    usart_regs_t *regs = usart_get_regs(id);

    BSP_ASSERT(cfg != NULL);
    BSP_ASSERT(cfg->baud != 0U);
    BSP_ASSERT(cfg->m <= USART_CR1_M_9BIT);
    BSP_ASSERT((cfg->m == USART_CR1_M_8BIT) || cfg->pce);
    BSP_ASSERT(cfg->ps <= USART_CR1_PS_ODD);
    BSP_ASSERT((cfg->stop == USART_CR2_STOP_1) || (cfg->stop == USART_CR2_STOP_2));

    uint32_t fck = (id == USART_ID_1) ? clock_get_pclk2() : clock_get_pclk1();
    uint32_t brr = (fck + (cfg->baud / 2U)) / cfg->baud;

    if ((brr < USART_BRR_MIN) || (brr > USART_BRR_MAX))
    {
        return -ERR_INVAL;
    }

    uint32_t cr1 = (cfg->m << USART_CR1_M_POS) | (cfg->ps << USART_CR1_PS_POS) |
                   (cfg->pce ? USART_CR1_PCE_MSK : 0U) | (cfg->te ? USART_CR1_TE_MSK : 0U) |
                   (cfg->re ? USART_CR1_RE_MSK : 0U);

    rcc_enable(g_usart_rcc_ids[id]);

    reg_write32(&regs->CR1, 0U);
    reg_write32(&regs->BRR, brr);
    reg_write32(&regs->CR2, cfg->stop << USART_CR2_STOP_POS);
    reg_write32(&regs->CR3, 0U);
    reg_write32(&regs->CR1, cr1);
    reg_set_bits32(&regs->CR1, USART_CR1_UE_MSK);

    /* Each loop iteration takes at least one HCLK cycle, so the bound covers the frames. */
    g_usart_state[id].timeout =
        USART_WAIT_FRAMES * USART_FRAME_BITS * (clock_get_hclk() / cfg->baud);
    g_usart_state[id].data_msk = (cfg->pce && (cfg->m == USART_CR1_M_8BIT)) ? 0x7FUL : 0xFFUL;
    g_usart_state[id].te       = cfg->te;
    g_usart_state[id].re       = cfg->re;

    /* Pins last: the enabled transmitter already holds TX high, so the line never glitches low. */
    if (cfg->te)
    {
        gpio_config(g_usart_tx_pins[id]);
    }
    if (cfg->re)
    {
        gpio_config(g_usart_rx_pins[id]);
    }
    return 0;
}

void usart_deinit(usart_id_t id)
{
    usart_regs_t *regs   = usart_get_regs(id);
    usart_state_t *state = &g_usart_state[id];

    if (state->timeout == 0U)
    {
        return;
    }

    if (state->te)
    {
        (void)usart_wait_flag(regs, USART_SR_TC_MSK, state->timeout);
        gpio_deinit(g_usart_tx_pins[id]);
    }
    if (state->re)
    {
        gpio_deinit(g_usart_rx_pins[id]);
    }

    int ret = rcc_reset(g_usart_rcc_ids[id]);

    BSP_ASSERT(ret == 0);
    (void)ret;
    rcc_disable(g_usart_rcc_ids[id]);

    state->timeout = 0U;
    state->te      = false;
    state->re      = false;
}

int usart_write(usart_id_t id, const void *buf, size_t len)
{
    usart_regs_t *regs   = usart_get_regs(id);
    const uint8_t *bytes = buf;

    BSP_ASSERT(g_usart_state[id].te);
    BSP_ASSERT((buf != NULL) || (len == 0U));

    for (size_t i = 0; i < len; i++)
    {
        int ret = usart_wait_flag(regs, USART_SR_TXE_MSK, g_usart_state[id].timeout);

        if (ret != 0)
        {
            return ret;
        }
        reg_write32(&regs->DR, bytes[i]);
    }
    return 0;
}

int usart_read(usart_id_t id, uint8_t *byte)
{
    usart_regs_t *regs = usart_get_regs(id);

    BSP_ASSERT(g_usart_state[id].re);
    BSP_ASSERT(byte != NULL);

    int ret = usart_wait_flag(regs, USART_SR_RXNE_MSK, g_usart_state[id].timeout);

    if (ret != 0)
    {
        return ret;
    }

    /* Reading SR then DR clears the error flags, so they come from this one SR read. */
    uint32_t sr = reg_read32(&regs->SR);

    *byte = (uint8_t)(reg_read32(&regs->DR) & g_usart_state[id].data_msk);
    return ((sr & USART_SR_ERR_MSK) != 0U) ? -ERR_IO : 0;
}

bool usart_get_rxne(usart_id_t id)
{
    return (reg_read32(&usart_get_regs(id)->SR) & USART_SR_RXNE_MSK) != 0U;
}
