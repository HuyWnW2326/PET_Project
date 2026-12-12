/* chip/stm32f103/src/tim.c */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/irq.h"
#include "arch/nvic.h"
#include "arch/reg.h"
#include "chip/clock.h"
#include "chip/gpio.h"
#include "chip/hardware/tim_regs.h"
#include "chip/irq.h"
#include "chip/pinmap.h"
#include "chip/rcc.h"
#include "chip/tim.h"
#include "lib/err.h"

#define TIM_NINST     3U
#define TIM_NCH       4U
#define TIM_NEVT      5U
#define TIM_REG16_MAX 0xFFFFUL
#define TIM_CCMR_HALF 0xFFUL /* one channel's byte of CCMRx */
#define TIM_CCER_CH   (TIM_CCER_CC1E_MSK | TIM_CCER_CC1P_MSK)
#define TIM_SR_FLAGS                                                                              \
    (TIM_SR_UIF_MSK | TIM_SR_CC1IF_MSK | TIM_SR_CC2IF_MSK | TIM_SR_CC3IF_MSK | TIM_SR_CC4IF_MSK | \
     TIM_SR_CC1OF_MSK | TIM_SR_CC2OF_MSK | TIM_SR_CC3OF_MSK | TIM_SR_CC4OF_MSK)
#define TIM_EVT_FLAGS \
    (TIM_SR_UIF_MSK | TIM_SR_CC1IF_MSK | TIM_SR_CC2IF_MSK | TIM_SR_CC3IF_MSK | TIM_SR_CC4IF_MSK)

typedef struct
{
    tim_cb_t cb;
    void *arg;
} tim_evt_slot_t;

typedef struct
{
    bool configured;
    bool pin_used[TIM_NCH];
    uint32_t pins[TIM_NCH];
    tim_evt_slot_t evts[TIM_NEVT];
} tim_state_t;

static tim_regs_t *const g_tim_ports[TIM_NINST] = {TIM2, TIM3, TIM4};
static const uint32_t g_tim_rcc_ids[TIM_NINST]  = {RCC_TIM2, RCC_TIM3, RCC_TIM4};
static const int g_tim_irqs[TIM_NINST]          = {IRQ_TIM2, IRQ_TIM3, IRQ_TIM4};

static const uint32_t g_tim_out_pins[TIM_NINST][TIM_NCH] = {
    {GPIO_TIM2_CH1OUT, GPIO_TIM2_CH2OUT, GPIO_TIM2_CH3OUT, GPIO_TIM2_CH4OUT},
    {GPIO_TIM3_CH1OUT, GPIO_TIM3_CH2OUT, GPIO_TIM3_CH3OUT, GPIO_TIM3_CH4OUT},
    {GPIO_TIM4_CH1OUT, GPIO_TIM4_CH2OUT, GPIO_TIM4_CH3OUT, GPIO_TIM4_CH4OUT},
};
static const uint32_t g_tim_in_pins[TIM_NINST][TIM_NCH] = {
    {GPIO_TIM2_CH1IN, GPIO_TIM2_CH2IN, GPIO_TIM2_CH3IN, GPIO_TIM2_CH4IN},
    {GPIO_TIM3_CH1IN, GPIO_TIM3_CH2IN, GPIO_TIM3_CH3IN, GPIO_TIM3_CH4IN},
    {GPIO_TIM4_CH1IN, GPIO_TIM4_CH2IN, GPIO_TIM4_CH3IN, GPIO_TIM4_CH4IN},
};

static tim_state_t g_tim_state[TIM_NINST];

static tim_regs_t *tim_get_regs(tim_id_t id)
{
    BSP_ASSERT((uint32_t)id < TIM_NINST);
    return g_tim_ports[id];
}

static uint32_t tim_get_ch(tim_ch_t ch)
{
    BSP_ASSERT((uint32_t)ch < TIM_NCH);
    return (uint32_t)ch;
}

static uint32_t tim_get_evt_bit(tim_evt_t evt)
{
    BSP_ASSERT((uint32_t)evt < TIM_NEVT);
    return 1UL << (uint32_t)evt;
}

static volatile uint32_t *tim_get_ccmr(tim_regs_t *regs, uint32_t ch)
{
    return (ch < 2U) ? &regs->CCMR1 : &regs->CCMR2;
}

static uint32_t tim_get_ccmr_shift(uint32_t ch)
{
    return (ch & 1U) * 8U;
}

static uint32_t tim_get_ccer_shift(uint32_t ch)
{
    return ch * 4U;
}

static volatile uint32_t *tim_get_ccr_reg(tim_regs_t *regs, uint32_t ch)
{
    switch (ch)
    {
    case 0U:
        return &regs->CCR1;
    case 1U:
        return &regs->CCR2;
    case 2U:
        return &regs->CCR3;
    default:
        return &regs->CCR4;
    }
}

/* SR is rc_w0: writing 1 leaves a flag alone, so only the given flags are cleared. */
static void tim_clear_sr(tim_regs_t *regs, uint32_t flags)
{
    reg_write32(&regs->SR, TIM_SR_FLAGS & ~flags);
}

/* PWM input puts two channels on one pin: keep it while another channel still uses it. */
static void tim_release_pin(tim_id_t id, uint32_t ch)
{
    tim_state_t *state = &g_tim_state[id];

    if (!state->pin_used[ch])
    {
        return;
    }
    state->pin_used[ch] = false;

    for (uint32_t i = 0; i < TIM_NCH; i++)
    {
        if (state->pin_used[i] && (state->pins[i] == state->pins[ch]))
        {
            return;
        }
    }
    gpio_deinit(state->pins[ch]);
}

static void tim_take_pin(tim_id_t id, uint32_t ch, uint32_t pin)
{
    tim_release_pin(id, ch);
    gpio_config(pin);
    g_tim_state[id].pins[ch]     = pin;
    g_tim_state[id].pin_used[ch] = true;
}

static void tim_ch_off(tim_regs_t *regs, uint32_t ch)
{
    reg_clear_bits32(&regs->CCER, TIM_CCER_CC1E_MSK << tim_get_ccer_shift(ch));
}

static int tim_isr(int irq, void *arg)
{
    tim_id_t id        = (tim_id_t)(uintptr_t)arg;
    tim_regs_t *regs   = g_tim_ports[id];
    tim_state_t *state = &g_tim_state[id];

    (void)irq;

    uint32_t pending = reg_read32(&regs->SR) & reg_read32(&regs->DIER) & TIM_EVT_FLAGS;

    tim_clear_sr(regs, pending);

    for (uint32_t evt = 0; evt < TIM_NEVT; evt++)
    {
        if (((pending & (1UL << evt)) != 0U) && (state->evts[evt].cb != NULL))
        {
            state->evts[evt].cb(id, (tim_evt_t)evt, state->evts[evt].arg);
        }
    }
    return 0;
}

uint32_t tim_get_clk(tim_id_t id)
{
    (void)tim_get_regs(id);
    return clock_get_timclk1();
}

void tim_config(tim_id_t id, const tim_cfg_t *cfg)
{
    tim_regs_t *regs   = tim_get_regs(id);
    tim_state_t *state = &g_tim_state[id];

    BSP_ASSERT(cfg != NULL);
    BSP_ASSERT(cfg->psc <= TIM_REG16_MAX);
    BSP_ASSERT((cfg->arr != 0U) && (cfg->arr <= TIM_REG16_MAX));
    BSP_ASSERT(cfg->dir <= TIM_CR1_DIR_DOWN);
    BSP_ASSERT(cfg->cms <= TIM_CR1_CMS_CENTER3);
    BSP_ASSERT((cfg->cms == TIM_CR1_CMS_EDGE) || (cfg->dir == TIM_CR1_DIR_UP));
    BSP_ASSERT(cfg->ckd <= TIM_CR1_CKD_DIV4);

    uint32_t cr1 = TIM_CR1_URS_MSK | (cfg->dir << TIM_CR1_DIR_POS) | (cfg->cms << TIM_CR1_CMS_POS) |
                   (cfg->ckd << TIM_CR1_CKD_POS) | (cfg->arpe ? TIM_CR1_ARPE_MSK : 0U) |
                   (cfg->opm ? TIM_CR1_OPM_MSK : 0U);

    rcc_enable(g_tim_rcc_ids[id]);

    /* Stopped first: CMS may leave edge-aligned mode only while CEN = 0. */
    reg_write32(&regs->CR1, 0U);
    reg_write32(&regs->PSC, cfg->psc);
    reg_write32(&regs->ARR, cfg->arr);
    reg_write32(&regs->CR1, cr1);

    /* PSC is always preloaded; without UG the first period would run with the old prescaler.
     * URS is already set, so UG does not raise UIF. */
    reg_write32(&regs->EGR, TIM_EGR_UG_MSK);

    if (!state->configured)
    {
        int ret = irq_attach(g_tim_irqs[id], tim_isr, (void *)(uintptr_t)id);

        BSP_ASSERT(ret == 0);
        (void)ret;
        nvic_enable_irq(g_tim_irqs[id]);
        state->configured = true;
    }
}

void tim_deinit(tim_id_t id)
{
    (void)tim_get_regs(id);
    tim_state_t *state = &g_tim_state[id];

    if (!state->configured)
    {
        return;
    }

    nvic_disable_irq(g_tim_irqs[id]);
    irq_detach(g_tim_irqs[id]);

    int ret = rcc_reset(g_tim_rcc_ids[id]);

    BSP_ASSERT(ret == 0);
    (void)ret;
    rcc_disable(g_tim_rcc_ids[id]);

    for (uint32_t ch = 0; ch < TIM_NCH; ch++)
    {
        tim_release_pin(id, ch);
    }
    for (uint32_t evt = 0; evt < TIM_NEVT; evt++)
    {
        state->evts[evt].cb  = NULL;
        state->evts[evt].arg = NULL;
    }
    state->configured = false;
}

void tim_oc_config(tim_id_t id, tim_ch_t ch, const tim_oc_cfg_t *cfg)
{
    tim_regs_t *regs = tim_get_regs(id);
    uint32_t c       = tim_get_ch(ch);

    BSP_ASSERT(g_tim_state[id].configured);
    BSP_ASSERT(cfg != NULL);
    BSP_ASSERT(cfg->ocm <= TIM_CCMR1_OCM_PWM2);
    BSP_ASSERT(cfg->ccr <= TIM_REG16_MAX);
    BSP_ASSERT((cfg->ocm < TIM_CCMR1_OCM_PWM1) || cfg->ocpe);

    uint32_t half = (TIM_CCMR1_CCS_OUTPUT << TIM_CCMR1_CC1S_POS) |
                    (cfg->ocm << TIM_CCMR1_OC1M_POS) | (cfg->ocpe ? TIM_CCMR1_OC1PE_MSK : 0U);
    uint32_t ccer = TIM_CCER_CC1E_MSK | (cfg->ccp ? TIM_CCER_CC1P_MSK : 0U);

    /* CCxS is writable only while the channel is off. */
    tim_ch_off(regs, c);
    reg_modify32(tim_get_ccmr(regs, c), TIM_CCMR_HALF << tim_get_ccmr_shift(c),
                 half << tim_get_ccmr_shift(c));
    reg_write32(tim_get_ccr_reg(regs, c), cfg->ccr);
    reg_modify32(&regs->CCER, TIM_CCER_CH << tim_get_ccer_shift(c), ccer << tim_get_ccer_shift(c));

    /* Pin last, so it switches to the timer only once the channel drives a defined level. */
    tim_take_pin(id, c, g_tim_out_pins[id][c]);
}

void tim_ic_config(tim_id_t id, tim_ch_t ch, const tim_ic_cfg_t *cfg)
{
    tim_regs_t *regs = tim_get_regs(id);
    uint32_t c       = tim_get_ch(ch);

    BSP_ASSERT(g_tim_state[id].configured);
    BSP_ASSERT(cfg != NULL);
    BSP_ASSERT((cfg->ccs == TIM_CCMR1_CCS_IN_DIRECT) || (cfg->ccs == TIM_CCMR1_CCS_IN_INDIRECT));
    BSP_ASSERT(cfg->icpsc <= TIM_CCMR1_ICPSC_DIV8);
    BSP_ASSERT(cfg->icf <= TIM_CCMR1_ICF_DTS_DIV32_N8);

    uint32_t half = (cfg->ccs << TIM_CCMR1_CC1S_POS) | (cfg->icpsc << TIM_CCMR1_IC1PSC_POS) |
                    (cfg->icf << TIM_CCMR1_IC1F_POS);
    uint32_t ccer = TIM_CCER_CC1E_MSK | (cfg->ccp ? TIM_CCER_CC1P_MSK : 0U);

    /* IN_INDIRECT reads the neighbour's input: TI2 for CH1, TI1 for CH2, TI4/TI3 for CH3/CH4. */
    uint32_t ti = (cfg->ccs == TIM_CCMR1_CCS_IN_DIRECT) ? c : (c ^ 1U);

    tim_ch_off(regs, c);
    reg_modify32(tim_get_ccmr(regs, c), TIM_CCMR_HALF << tim_get_ccmr_shift(c),
                 half << tim_get_ccmr_shift(c));
    reg_modify32(&regs->CCER, TIM_CCER_CH << tim_get_ccer_shift(c), ccer << tim_get_ccer_shift(c));

    tim_take_pin(id, c, g_tim_in_pins[id][ti]);
}

void tim_ch_deinit(tim_id_t id, tim_ch_t ch)
{
    tim_regs_t *regs = tim_get_regs(id);
    uint32_t c       = tim_get_ch(ch);

    BSP_ASSERT(g_tim_state[id].configured);

    reg_clear_bits32(&regs->CCER, TIM_CCER_CH << tim_get_ccer_shift(c));
    reg_clear_bits32(tim_get_ccmr(regs, c), TIM_CCMR_HALF << tim_get_ccmr_shift(c));
    tim_release_pin(id, c);
}

void tim_set_slave_mode(tim_id_t id, uint32_t sms, uint32_t ts)
{
    tim_regs_t *regs = tim_get_regs(id);

    BSP_ASSERT(g_tim_state[id].configured);
    BSP_ASSERT(sms <= TIM_SMCR_SMS_RESET);
    BSP_ASSERT((sms != TIM_SMCR_SMS_RESET) || (ts == TIM_SMCR_TS_TI1FP1) ||
               (ts == TIM_SMCR_TS_TI2FP2));

    uint32_t ts_val = (sms == TIM_SMCR_SMS_RESET) ? ts : 0U;

    /* TS may change only while the slave mode is disabled. */
    reg_clear_bits32(&regs->SMCR, TIM_SMCR_SMS_MSK);
    reg_modify32(&regs->SMCR, TIM_SMCR_TS_MSK, ts_val << TIM_SMCR_TS_POS);
    reg_modify32(&regs->SMCR, TIM_SMCR_SMS_MSK, sms << TIM_SMCR_SMS_POS);
}

void tim_start(tim_id_t id)
{
    reg_set_bits32(&tim_get_regs(id)->CR1, TIM_CR1_CEN_MSK);
}

void tim_stop(tim_id_t id)
{
    reg_clear_bits32(&tim_get_regs(id)->CR1, TIM_CR1_CEN_MSK);
}

void tim_generate_update(tim_id_t id)
{
    reg_write32(&tim_get_regs(id)->EGR, TIM_EGR_UG_MSK);
}

void tim_set_arr(tim_id_t id, uint32_t arr)
{
    BSP_ASSERT((arr != 0U) && (arr <= TIM_REG16_MAX));
    reg_write32(&tim_get_regs(id)->ARR, arr);
}

void tim_set_ccr(tim_id_t id, tim_ch_t ch, uint32_t ccr)
{
    BSP_ASSERT(ccr <= TIM_REG16_MAX);
    reg_write32(tim_get_ccr_reg(tim_get_regs(id), tim_get_ch(ch)), ccr);
}

uint32_t tim_get_ccr(tim_id_t id, tim_ch_t ch)
{
    return reg_read32(tim_get_ccr_reg(tim_get_regs(id), tim_get_ch(ch))) & TIM_REG16_MAX;
}

uint32_t tim_get_cnt(tim_id_t id)
{
    return reg_read32(&tim_get_regs(id)->CNT) & TIM_CNT_CNT_MSK;
}

void tim_set_cnt(tim_id_t id, uint32_t cnt)
{
    BSP_ASSERT(cnt <= TIM_REG16_MAX);
    reg_write32(&tim_get_regs(id)->CNT, cnt);
}

uint32_t tim_get_dir(tim_id_t id)
{
    return (reg_read32(&tim_get_regs(id)->CR1) & TIM_CR1_DIR_MSK) >> TIM_CR1_DIR_POS;
}

int tim_attach(tim_id_t id, tim_evt_t evt, tim_cb_t cb, void *arg)
{
    tim_regs_t *regs     = tim_get_regs(id);
    uint32_t bit         = tim_get_evt_bit(evt);
    tim_evt_slot_t *slot = &g_tim_state[id].evts[evt];

    BSP_ASSERT(g_tim_state[id].configured);
    BSP_ASSERT(cb != NULL);

    if (slot->cb != NULL)
    {
        return -ERR_BUSY;
    }

    slot->arg = arg;
    slot->cb  = cb;
    tim_clear_sr(regs, bit); /* drop an event seen before the callback existed */
    reg_set_bits32(&regs->DIER, bit);
    return 0;
}

void tim_detach(tim_id_t id, tim_evt_t evt)
{
    tim_regs_t *regs     = tim_get_regs(id);
    uint32_t bit         = tim_get_evt_bit(evt);
    tim_evt_slot_t *slot = &g_tim_state[id].evts[evt];

    BSP_ASSERT(g_tim_state[id].configured);

    reg_clear_bits32(&regs->DIER, bit);
    tim_clear_sr(regs, bit);
    slot->cb  = NULL;
    slot->arg = NULL;
}

bool tim_get_event(tim_id_t id, tim_evt_t evt)
{
    return (reg_read32(&tim_get_regs(id)->SR) & tim_get_evt_bit(evt)) != 0U;
}

void tim_clear_event(tim_id_t id, tim_evt_t evt)
{
    tim_clear_sr(tim_get_regs(id), tim_get_evt_bit(evt));
}

bool tim_get_ccof(tim_id_t id, tim_ch_t ch)
{
    return (reg_read32(&tim_get_regs(id)->SR) & (TIM_SR_CC1OF_MSK << tim_get_ch(ch))) != 0U;
}

void tim_clear_ccof(tim_id_t id, tim_ch_t ch)
{
    tim_clear_sr(tim_get_regs(id), TIM_SR_CC1OF_MSK << tim_get_ch(ch));
}
