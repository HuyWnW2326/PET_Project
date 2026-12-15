/* chip/stm32f103/src/usart.c */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/critical.h"
#include "arch/irq.h"
#include "arch/nvic.h"
#include "arch/reg.h"
#include "chip/clock.h"
#include "chip/dma.h"
#include "chip/gpio.h"
#include "chip/hardware/usart_regs.h"
#include "chip/irq.h"
#include "chip/pinmap.h"
#include "chip/rcc.h"
#include "chip/usart.h"
#include "lib/err.h"

#define USART_NINST       3U
#define USART_NEVT        2U
#define USART_DMA_NDT_MAX 0xFFFFUL
#define USART_FRAME_BITS  12U /* longest frame: start, 9 data, 2 stop */
#define USART_WAIT_FRAMES 4U
#define USART_BRR_MIN     16U /* USARTDIV >= 1 */
#define USART_BRR_MAX     0xFFFFUL
#define USART_SR_ERR_MSK  (USART_SR_ORE_MSK | USART_SR_NE_MSK | USART_SR_FE_MSK | USART_SR_PE_MSK)

typedef struct
{
    usart_cb_t cb;
    void *arg;
} usart_evt_slot_t;

typedef struct
{
    bool configured;
    uint32_t timeout; /* loop bound */
    uint32_t data_msk;
    bool te;
    bool re;
    bool dmat;
    bool rx_on;
    volatile uint8_t *rx_buf;
    uint32_t rx_msk;
    volatile uint32_t rx_head; /* written by the dispatcher only */
    volatile uint32_t rx_tail; /* written by usart_rx_read() only */
    volatile uint32_t rx_lost;
    volatile uint32_t rx_bad;
    volatile bool tx_busy;
    usart_evt_slot_t evts[USART_NEVT];
} usart_state_t;

static usart_regs_t *const g_usart_ports[USART_NINST] = {USART1, USART2, USART3};
static const uint32_t g_usart_rcc_ids[USART_NINST]    = {RCC_USART1, RCC_USART2, RCC_USART3};
static const uint32_t g_usart_tx_pins[USART_NINST]    = {GPIO_USART1_TX, GPIO_USART2_TX,
                                                         GPIO_USART3_TX};
static const uint32_t g_usart_rx_pins[USART_NINST]    = {GPIO_USART1_RX, GPIO_USART2_RX,
                                                         GPIO_USART3_RX};
static const int g_usart_irqs[USART_NINST]            = {IRQ_USART1, IRQ_USART2, IRQ_USART3};
static const dma_ch_t g_usart_tx_chs[USART_NINST]     = {DMA_CH_USART1_TX, DMA_CH_USART2_TX,
                                                         DMA_CH_USART3_TX};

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

static void usart_notify(usart_id_t id, usart_evt_t evt)
{
    usart_evt_slot_t *slot = &g_usart_state[id].evts[evt];

    if (slot->cb != NULL)
    {
        slot->cb(id, evt, slot->arg);
    }
}

static int usart_isr(int irq, void *arg)
{
    usart_id_t id        = (usart_id_t)(uintptr_t)arg;
    usart_regs_t *regs   = g_usart_ports[id];
    usart_state_t *state = &g_usart_state[id];

    (void)irq;

    /* A request latched just before usart_rx_stop() leaves the byte for the polling calls. */
    if ((reg_read32(&regs->CR1) & USART_CR1_RXNEIE_MSK) == 0U)
    {
        return 0;
    }

    uint32_t sr = reg_read32(&regs->SR);

    if ((sr & (USART_SR_RXNE_MSK | USART_SR_ORE_MSK)) == 0U)
    {
        return 0;
    }

    /* Reading SR then DR clears the error flags, so they come from this one SR read. */
    uint8_t byte = (uint8_t)(reg_read32(&regs->DR) & state->data_msk);

    if ((sr & USART_SR_ORE_MSK) != 0U)
    {
        state->rx_lost++;
    }
    if ((sr & (USART_SR_NE_MSK | USART_SR_FE_MSK | USART_SR_PE_MSK)) != 0U)
    {
        state->rx_bad++;
        return 0;
    }

    uint32_t head = state->rx_head;

    if ((head - state->rx_tail) > state->rx_msk)
    {
        state->rx_lost++;
        return 0;
    }

    state->rx_buf[head & state->rx_msk] = byte;
    state->rx_head                      = head + 1U;
    usart_notify(id, USART_EVT_RX);
    return 0;
}

static void usart_dma_tx_isr(dma_ch_t ch, dma_evt_t evt, void *arg)
{
    usart_id_t id = (usart_id_t)(uintptr_t)arg;

    /* TE means a bad buffer address. */
    BSP_ASSERT(evt == DMA_EVT_TC);
    (void)evt;

    /* EN stays set after TC; dma_config() needs the channel stopped. */
    dma_stop(ch);
    g_usart_state[id].tx_busy = false;
    usart_notify(id, USART_EVT_TX);
}

static void usart_config_dma(usart_id_t id, bool dmat)
{
    usart_state_t *state = &g_usart_state[id];
    dma_ch_t ch          = g_usart_tx_chs[id];

    if (!dmat)
    {
        if (state->dmat)
        {
            dma_deinit(ch);
        }
        return;
    }

    /* 16-bit writes to DR: the USART registers take 16- or 32-bit accesses. */
    const dma_cfg_t cfg = {.dir   = DMA_CCR_DIR_FROM_MEM,
                           .psize = DMA_CCR_PSIZE_16BIT,
                           .msize = DMA_CCR_MSIZE_8BIT,
                           .pl    = DMA_CCR_PL_LOW,
                           .minc  = true};

    dma_config(ch, &cfg);
    if (!state->dmat)
    {
        int ret = dma_attach(ch, DMA_EVT_TC, usart_dma_tx_isr, (void *)(uintptr_t)id);

        BSP_ASSERT(ret == 0);
        ret = dma_attach(ch, DMA_EVT_TE, usart_dma_tx_isr, (void *)(uintptr_t)id);
        BSP_ASSERT(ret == 0);
        (void)ret;
    }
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
    BSP_ASSERT(cfg->te || !cfg->dmat);
    BSP_ASSERT(!g_usart_state[id].rx_on && !g_usart_state[id].tx_busy);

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
    reg_write32(&regs->CR3, cfg->dmat ? USART_CR3_DMAT_MSK : 0U);
    reg_write32(&regs->CR1, cr1);
    reg_set_bits32(&regs->CR1, USART_CR1_UE_MSK);

    /* Each loop iteration takes at least one HCLK cycle, so the bound covers the frames. */
    g_usart_state[id].timeout =
        USART_WAIT_FRAMES * USART_FRAME_BITS * (clock_get_hclk() / cfg->baud);
    g_usart_state[id].data_msk = (cfg->pce && (cfg->m == USART_CR1_M_8BIT)) ? 0x7FUL : 0xFFUL;
    g_usart_state[id].te       = cfg->te;
    g_usart_state[id].re       = cfg->re;

    usart_config_dma(id, cfg->dmat);
    g_usart_state[id].dmat = cfg->dmat;

    if (!g_usart_state[id].configured)
    {
        int ret = irq_attach(g_usart_irqs[id], usart_isr, (void *)(uintptr_t)id);

        BSP_ASSERT(ret == 0);
        (void)ret;
        nvic_enable_irq(g_usart_irqs[id]);
        g_usart_state[id].configured = true;
    }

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

    if (!state->configured)
    {
        return;
    }

    reg_clear_bits32(&regs->CR1, USART_CR1_RXNEIE_MSK);
    state->rx_on = false;
    if (state->dmat)
    {
        dma_deinit(g_usart_tx_chs[id]);
        state->dmat    = false;
        state->tx_busy = false;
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
    nvic_disable_irq(g_usart_irqs[id]);
    irq_detach(g_usart_irqs[id]);
    rcc_disable(g_usart_rcc_ids[id]);

    for (uint32_t i = 0; i < USART_NEVT; i++)
    {
        state->evts[i].cb  = NULL;
        state->evts[i].arg = NULL;
    }
    state->rx_buf     = NULL;
    state->te         = false;
    state->re         = false;
    state->configured = false;
}

int usart_write(usart_id_t id, const void *buf, size_t len)
{
    usart_regs_t *regs   = usart_get_regs(id);
    const uint8_t *bytes = buf;

    BSP_ASSERT(g_usart_state[id].te);
    BSP_ASSERT(!g_usart_state[id].tx_busy);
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
    BSP_ASSERT(!g_usart_state[id].rx_on);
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

void usart_rx_start(usart_id_t id, uint8_t *buf, size_t size)
{
    usart_regs_t *regs   = usart_get_regs(id);
    usart_state_t *state = &g_usart_state[id];

    BSP_ASSERT(state->re);
    BSP_ASSERT(!state->rx_on);
    BSP_ASSERT(buf != NULL);
    BSP_ASSERT((size >= 2U) && ((size & (size - 1U)) == 0U));

    state->rx_buf  = buf;
    state->rx_msk  = (uint32_t)size - 1U;
    state->rx_head = 0U;
    state->rx_tail = 0U;
    state->rx_lost = 0U;
    state->rx_bad  = 0U;
    state->rx_on   = true;

    /* Drop a byte and the error flags left from before. */
    (void)reg_read32(&regs->SR);
    (void)reg_read32(&regs->DR);
    reg_set_bits32(&regs->CR1, USART_CR1_RXNEIE_MSK);
}

void usart_rx_stop(usart_id_t id)
{
    usart_regs_t *regs = usart_get_regs(id);

    if (!g_usart_state[id].rx_on)
    {
        return;
    }
    reg_clear_bits32(&regs->CR1, USART_CR1_RXNEIE_MSK);
    g_usart_state[id].rx_on = false;
}

size_t usart_rx_read(usart_id_t id, uint8_t *buf, size_t len)
{
    usart_state_t *state = &g_usart_state[id];

    (void)usart_get_regs(id);
    BSP_ASSERT(state->rx_buf != NULL);
    BSP_ASSERT((buf != NULL) || (len == 0U));

    uint32_t tail  = state->rx_tail;
    uint32_t avail = state->rx_head - tail;
    size_t n       = (len < avail) ? len : avail;

    for (size_t i = 0; i < n; i++)
    {
        buf[i] = state->rx_buf[(tail + i) & state->rx_msk];
    }
    state->rx_tail = tail + (uint32_t)n;
    return n;
}

void usart_rx_get_stats(usart_id_t id, usart_rx_stats_t *stats)
{
    (void)usart_get_regs(id);
    BSP_ASSERT(stats != NULL);

    stats->lost = g_usart_state[id].rx_lost;
    stats->bad  = g_usart_state[id].rx_bad;
}

int usart_tx_start(usart_id_t id, const void *buf, size_t len)
{
    usart_regs_t *regs   = usart_get_regs(id);
    usart_state_t *state = &g_usart_state[id];

    BSP_ASSERT(state->dmat);
    BSP_ASSERT(buf != NULL);
    BSP_ASSERT((len != 0U) && (len <= USART_DMA_NDT_MAX));

    uint32_t primask = critical_enter();
    bool busy        = state->tx_busy;

    state->tx_busy = true;
    critical_exit(primask);

    if (busy)
    {
        return -ERR_BUSY;
    }

    /* TC is rc_w0; RXNE, the other rc_w0 flag in use, is written 1 and stays. */
    reg_write32(&regs->SR, USART_SR_RXNE_MSK);
    dma_start(g_usart_tx_chs[id], (uintptr_t)&regs->DR, (uintptr_t)buf, (uint32_t)len);
    return 0;
}

bool usart_tx_busy(usart_id_t id)
{
    (void)usart_get_regs(id);
    return g_usart_state[id].tx_busy;
}

int usart_attach(usart_id_t id, usart_evt_t evt, usart_cb_t cb, void *arg)
{
    (void)usart_get_regs(id);
    BSP_ASSERT((uint32_t)evt < USART_NEVT);
    BSP_ASSERT(g_usart_state[id].configured);
    BSP_ASSERT(cb != NULL);

    usart_evt_slot_t *slot = &g_usart_state[id].evts[evt];

    if (slot->cb != NULL)
    {
        return -ERR_BUSY;
    }
    slot->arg = arg;
    slot->cb  = cb;
    return 0;
}

void usart_detach(usart_id_t id, usart_evt_t evt)
{
    (void)usart_get_regs(id);
    BSP_ASSERT((uint32_t)evt < USART_NEVT);

    usart_evt_slot_t *slot = &g_usart_state[id].evts[evt];

    slot->cb  = NULL;
    slot->arg = NULL;
}
