/* chip/stm32f103/include/chip/tim.h */

#ifndef CHIP_TIM_H
#define CHIP_TIM_H

#include <stdbool.h>
#include <stdint.h>

#include "chip/hardware/tim_regs.h"

/* General-purpose timers TIM2..4. */

typedef enum
{
    TIM_ID_2,
    TIM_ID_3,
    TIM_ID_4
} tim_id_t;

typedef enum
{
    TIM_CH_1,
    TIM_CH_2,
    TIM_CH_3,
    TIM_CH_4
} tim_ch_t;

/* Numbered like the DIER and SR bits. */
typedef enum
{
    TIM_EVT_UPDATE,
    TIM_EVT_CC1,
    TIM_EVT_CC2,
    TIM_EVT_CC3,
    TIM_EVT_CC4
} tim_evt_t;

/* Runs in interrupt context; the event flag is already cleared. */
typedef void (*tim_cb_t)(tim_id_t id, tim_evt_t evt, void *arg);

/* Update rate = tim_get_clk() / ((psc + 1) * (arr + 1)), doubled period in the center-aligned
 * modes. dir: TIM_CR1_DIR_* (UP in the center-aligned modes), cms: TIM_CR1_CMS_*,
 * ckd: TIM_CR1_CKD_*. Example, 1 kHz update at 72 MHz:
 *   {.psc = 71, .arr = 999, .dir = TIM_CR1_DIR_UP, .cms = TIM_CR1_CMS_EDGE, .arpe = true} */
typedef struct
{
    uint32_t psc; /* 0..0xFFFF */
    uint32_t arr; /* 1..0xFFFF */
    uint32_t dir;
    uint32_t cms;
    uint32_t ckd;
    bool arpe; /* ARR changes take effect at the next update event */
    bool opm;  /* stop at the next update event */
} tim_cfg_t;

/* ocm: TIM_CCMR1_OCM_*; the PWM modes need ocpe. ccp: active low. */
typedef struct
{
    uint32_t ocm;
    uint32_t ccr; /* 0..0xFFFF */
    bool ocpe;    /* CCR changes take effect at the next update event */
    bool ccp;
} tim_oc_cfg_t;

/* ccs: TIM_CCMR1_CCS_IN_*, icpsc: TIM_CCMR1_ICPSC_*, icf: TIM_CCMR1_ICF_*. ccp: falling edge. */
typedef struct
{
    uint32_t ccs;
    uint32_t icpsc;
    uint32_t icf;
    bool ccp;
} tim_ic_cfg_t;

/* Counter clock before the prescaler, in Hz. */
uint32_t tim_get_clk(tim_id_t id);

/* Enable the instance clock and its vector, stop the counter, load PSC and ARR at once without
 * raising an update interrupt. Only a counter overflow/underflow sets the update flag. The
 * counter stays stopped until tim_start(). Call while the instance is idle. */
void tim_config(tim_id_t id, const tim_cfg_t *cfg);

/* Disable the vector, reset and stop the instance, release the channel pins, drop callbacks. */
void tim_deinit(tim_id_t id);

/* Output compare or PWM on a channel, then its CHxOUT pin. A PWM channel compares even while
 * the counter is stopped, so the pin may go active as soon as it is configured. */
void tim_oc_config(tim_id_t id, tim_ch_t ch, const tim_oc_cfg_t *cfg);

/* Input capture on a channel, then the pin of the selected TI input. */
void tim_ic_config(tim_id_t id, tim_ch_t ch, const tim_ic_cfg_t *cfg);

/* Switch the channel off and return its pin to reset. */
void tim_ch_deinit(tim_id_t id, tim_ch_t ch);

/* sms: TIM_SMCR_SMS_*; ts: TIM_SMCR_TS_TI1FP1/TI2FP2 with SMS_RESET, ignored otherwise.
 * Encoder: CH1 and CH2 as IN_DIRECT inputs, then SMS_ENCODER1..3.
 * PWM input on TI1: CH1 IN_DIRECT rising, CH2 IN_INDIRECT falling, then SMS_RESET, TS_TI1FP1;
 * CCR1 is the period and CCR2 the high time, in counter ticks. */
void tim_set_slave_mode(tim_id_t id, uint32_t sms, uint32_t ts);

/* Counter enable */
void tim_start(tim_id_t id);
void tim_stop(tim_id_t id);

/* Load the preloaded registers now and clear the counter, without an update interrupt. */
void tim_generate_update(tim_id_t id);

/* Single register accesses, safe from any context. */
void tim_set_arr(tim_id_t id, uint32_t arr);
void tim_set_ccr(tim_id_t id, tim_ch_t ch, uint32_t ccr);
uint32_t tim_get_ccr(tim_id_t id, tim_ch_t ch); /* input: also clears CCxIF */
uint32_t tim_get_cnt(tim_id_t id);
void tim_set_cnt(tim_id_t id, uint32_t cnt);
uint32_t tim_get_dir(tim_id_t id); /* TIM_CR1_DIR_*; set by hardware in the encoder modes */

/* Callback and DIER bit. Call at initialisation or from one context only. */
int tim_attach(tim_id_t id, tim_evt_t evt, tim_cb_t cb, void *arg); /* -ERR_BUSY if attached */
void tim_detach(tim_id_t id, tim_evt_t evt);

/* Polling without interrupts */
bool tim_get_event(tim_id_t id, tim_evt_t evt);
void tim_clear_event(tim_id_t id, tim_evt_t evt);

/* Overcapture: a capture arrived while CCxIF was still set. */
bool tim_get_ccof(tim_id_t id, tim_ch_t ch);
void tim_clear_ccof(tim_id_t id, tim_ch_t ch);

#endif /* CHIP_TIM_H */
