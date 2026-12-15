/* chip/stm32f103/src/dma.c */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/irq.h"
#include "arch/nvic.h"
#include "arch/reg.h"
#include "chip/dma.h"
#include "chip/hardware/dma_regs.h"
#include "chip/irq.h"
#include "chip/rcc.h"
#include "lib/err.h"

#define DMA_NCH        7U
#define DMA_NEVT       3U
#define DMA_GROUP_BITS 4U /* flags per channel in ISR and IFCR */
#define DMA_GROUP_MSK  (DMA_ISR_GIF1_MSK | DMA_ISR_TCIF1_MSK | DMA_ISR_HTIF1_MSK | DMA_ISR_TEIF1_MSK)
#define DMA_EVT_FLAGS  (DMA_ISR_TCIF1_MSK | DMA_ISR_HTIF1_MSK | DMA_ISR_TEIF1_MSK)
#define DMA_CCR_MODE_MSK                                                        \
    (DMA_CCR_DIR_MSK | DMA_CCR_CIRC_MSK | DMA_CCR_PINC_MSK | DMA_CCR_MINC_MSK | \
     DMA_CCR_PSIZE_MSK | DMA_CCR_MSIZE_MSK | DMA_CCR_PL_MSK | DMA_CCR_MEM2MEM_MSK)

typedef struct
{
    dma_cb_t cb;
    void *arg;
} dma_evt_slot_t;

typedef struct
{
    bool configured;
    uint32_t psize;
    uint32_t msize;
    dma_evt_slot_t evts[DMA_NEVT];
} dma_state_t;

static const int g_dma_irqs[DMA_NCH] = {IRQ_DMA1_CHANNEL1, IRQ_DMA1_CHANNEL2, IRQ_DMA1_CHANNEL3,
                                        IRQ_DMA1_CHANNEL4, IRQ_DMA1_CHANNEL5, IRQ_DMA1_CHANNEL6,
                                        IRQ_DMA1_CHANNEL7};

static dma_state_t g_dma_state[DMA_NCH];

static dma_channel_regs_t *dma_get_regs(dma_ch_t ch)
{
    BSP_ASSERT((uint32_t)ch < DMA_NCH);
    return &DMA1->CHANNEL[ch];
}

static uint32_t dma_get_shift(dma_ch_t ch)
{
    return (uint32_t)ch * DMA_GROUP_BITS;
}

static uint32_t dma_get_evt_bit(dma_evt_t evt)
{
    BSP_ASSERT((evt >= DMA_EVT_TC) && (evt <= DMA_EVT_TE));
    return 1UL << (uint32_t)evt;
}

static int dma_isr(int irq, void *arg)
{
    dma_ch_t ch              = (dma_ch_t)(uintptr_t)arg;
    dma_channel_regs_t *regs = &DMA1->CHANNEL[ch];
    dma_state_t *state       = &g_dma_state[ch];
    uint32_t shift           = dma_get_shift(ch);

    (void)irq;

    /* The enable bits sit at the same positions as the flags of the channel's group. */
    uint32_t pending = (reg_read32(&DMA1->ISR) >> shift) & reg_read32(&regs->CCR) & DMA_EVT_FLAGS;

    /* GIF stays: clearing it while a transfer error is raised would keep the channel running. */
    reg_write32(&DMA1->IFCR, pending << shift);

    for (uint32_t evt = DMA_EVT_TC; evt <= DMA_EVT_TE; evt++)
    {
        dma_evt_slot_t *slot = &state->evts[evt - 1U];

        if (((pending & (1UL << evt)) != 0U) && (slot->cb != NULL))
        {
            slot->cb(ch, (dma_evt_t)evt, slot->arg);
        }
    }
    return 0;
}

void dma_config(dma_ch_t ch, const dma_cfg_t *cfg)
{
    dma_channel_regs_t *regs = dma_get_regs(ch);
    dma_state_t *state       = &g_dma_state[ch];

    BSP_ASSERT(cfg != NULL);
    BSP_ASSERT(cfg->dir <= DMA_CCR_DIR_FROM_MEM);
    BSP_ASSERT(cfg->psize <= DMA_CCR_PSIZE_32BIT);
    BSP_ASSERT(cfg->msize <= DMA_CCR_MSIZE_32BIT);
    BSP_ASSERT(cfg->pl <= DMA_CCR_PL_VERY_HIGH);
    BSP_ASSERT(!(cfg->circ && cfg->mem2mem));

    uint32_t ccr = (cfg->dir << DMA_CCR_DIR_POS) | (cfg->psize << DMA_CCR_PSIZE_POS) |
                   (cfg->msize << DMA_CCR_MSIZE_POS) | (cfg->pl << DMA_CCR_PL_POS) |
                   (cfg->pinc ? DMA_CCR_PINC_MSK : 0U) | (cfg->minc ? DMA_CCR_MINC_MSK : 0U) |
                   (cfg->circ ? DMA_CCR_CIRC_MSK : 0U) | (cfg->mem2mem ? DMA_CCR_MEM2MEM_MSK : 0U);

    rcc_enable(RCC_DMA1);
    BSP_ASSERT((reg_read32(&regs->CCR) & DMA_CCR_EN_MSK) == 0U);

    /* The interrupt-enable bits belong to dma_attach() and stay as they are. */
    reg_modify32(&regs->CCR, DMA_CCR_MODE_MSK, ccr);
    state->psize = cfg->psize;
    state->msize = cfg->msize;

    if (!state->configured)
    {
        int ret = irq_attach(g_dma_irqs[ch], dma_isr, (void *)(uintptr_t)ch);

        BSP_ASSERT(ret == 0);
        (void)ret;
        nvic_enable_irq(g_dma_irqs[ch]);
        state->configured = true;
    }
}

void dma_deinit(dma_ch_t ch)
{
    dma_channel_regs_t *regs = dma_get_regs(ch);
    dma_state_t *state       = &g_dma_state[ch];

    if (!state->configured)
    {
        return;
    }

    nvic_disable_irq(g_dma_irqs[ch]);
    irq_detach(g_dma_irqs[ch]);

    /* AHB has no reset register: the channel is cleared by hand, CCR first to stop it. */
    reg_write32(&regs->CCR, 0U);
    reg_write32(&regs->CNDTR, 0U);
    reg_write32(&regs->CPAR, 0U);
    reg_write32(&regs->CMAR, 0U);
    reg_write32(&DMA1->IFCR, DMA_GROUP_MSK << dma_get_shift(ch));

    for (uint32_t i = 0; i < DMA_NEVT; i++)
    {
        state->evts[i].cb  = NULL;
        state->evts[i].arg = NULL;
    }
    state->configured = false;

    for (uint32_t i = 0; i < DMA_NCH; i++)
    {
        if (g_dma_state[i].configured)
        {
            return;
        }
    }
    rcc_disable(RCC_DMA1);
}

void dma_start(dma_ch_t ch, uintptr_t cpar, uintptr_t cmar, uint32_t ndt)
{
    dma_channel_regs_t *regs = dma_get_regs(ch);
    dma_state_t *state       = &g_dma_state[ch];

    (void)state;
    BSP_ASSERT(state->configured);
    BSP_ASSERT((ndt != 0U) && (ndt <= DMA_CNDTR_NDT_MSK));
    BSP_ASSERT((cpar & ((1UL << state->psize) - 1U)) == 0U);
    BSP_ASSERT((cmar & ((1UL << state->msize) - 1U)) == 0U);

    /* CNDTR is writable only while EN = 0. */
    reg_clear_bits32(&regs->CCR, DMA_CCR_EN_MSK);
    reg_write32(&regs->CPAR, (uint32_t)cpar);
    reg_write32(&regs->CMAR, (uint32_t)cmar);
    reg_write32(&regs->CNDTR, ndt);

    /* The channel is stopped, so GIF may be cleared with the others. */
    reg_write32(&DMA1->IFCR, DMA_GROUP_MSK << dma_get_shift(ch));
    reg_set_bits32(&regs->CCR, DMA_CCR_EN_MSK);
}

void dma_stop(dma_ch_t ch)
{
    reg_clear_bits32(&dma_get_regs(ch)->CCR, DMA_CCR_EN_MSK);
}

uint32_t dma_get_ndt(dma_ch_t ch)
{
    return reg_read32(&dma_get_regs(ch)->CNDTR) & DMA_CNDTR_NDT_MSK;
}

int dma_attach(dma_ch_t ch, dma_evt_t evt, dma_cb_t cb, void *arg)
{
    dma_channel_regs_t *regs = dma_get_regs(ch);
    uint32_t bit             = dma_get_evt_bit(evt);
    dma_evt_slot_t *slot     = &g_dma_state[ch].evts[evt - 1];

    BSP_ASSERT(g_dma_state[ch].configured);
    BSP_ASSERT(cb != NULL);
    BSP_ASSERT((reg_read32(&regs->CCR) & DMA_CCR_EN_MSK) == 0U);

    if (slot->cb != NULL)
    {
        return -ERR_BUSY;
    }

    slot->arg = arg;
    slot->cb  = cb;
    reg_write32(&DMA1->IFCR, bit << dma_get_shift(ch)); /* drop an event seen before the callback */
    reg_set_bits32(&regs->CCR, bit);
    return 0;
}

void dma_detach(dma_ch_t ch, dma_evt_t evt)
{
    dma_channel_regs_t *regs = dma_get_regs(ch);
    uint32_t bit             = dma_get_evt_bit(evt);
    dma_evt_slot_t *slot     = &g_dma_state[ch].evts[evt - 1];

    BSP_ASSERT(g_dma_state[ch].configured);
    BSP_ASSERT((reg_read32(&regs->CCR) & DMA_CCR_EN_MSK) == 0U);

    reg_clear_bits32(&regs->CCR, bit);
    reg_write32(&DMA1->IFCR, bit << dma_get_shift(ch));
    slot->cb  = NULL;
    slot->arg = NULL;
}

bool dma_get_event(dma_ch_t ch, dma_evt_t evt)
{
    (void)dma_get_regs(ch);
    uint32_t bit = dma_get_evt_bit(evt);

    return ((reg_read32(&DMA1->ISR) >> dma_get_shift(ch)) & bit) != 0U;
}

void dma_clear_event(dma_ch_t ch, dma_evt_t evt)
{
    (void)dma_get_regs(ch);
    reg_write32(&DMA1->IFCR, dma_get_evt_bit(evt) << dma_get_shift(ch));
}
