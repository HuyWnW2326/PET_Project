/* chip/stm32f103/include/chip/hardware/tim_regs.h */

#ifndef CHIP_HARDWARE_TIM_REGS_H
#define CHIP_HARDWARE_TIM_REGS_H

#include <stdint.h>

#include "chip/memmap.h"

/* 16- or 32-bit writes; clock: RCC_TIMx. */

typedef struct
{
    volatile uint32_t CR1;   /* 0x00 */
    volatile uint32_t CR2;   /* 0x04, out of scope */
    volatile uint32_t SMCR;  /* 0x08 */
    volatile uint32_t DIER;  /* 0x0C */
    volatile uint32_t SR;    /* 0x10, rc_w0 */
    volatile uint32_t EGR;   /* 0x14, write-only */
    volatile uint32_t CCMR1; /* 0x18 */
    volatile uint32_t CCMR2; /* 0x1C */
    volatile uint32_t CCER;  /* 0x20 */
    volatile uint32_t CNT;   /* 0x24 */
    volatile uint32_t PSC;   /* 0x28, always preloaded */
    volatile uint32_t ARR;   /* 0x2C */
    volatile uint32_t RCR;   /* 0x30, TIM1 only */
    volatile uint32_t CCR1;  /* 0x34 */
    volatile uint32_t CCR2;  /* 0x38 */
    volatile uint32_t CCR3;  /* 0x3C */
    volatile uint32_t CCR4;  /* 0x40 */
    volatile uint32_t BDTR;  /* 0x44, TIM1 only */
    volatile uint32_t DCR;   /* 0x48, out of scope */
    volatile uint32_t DMAR;  /* 0x4C, out of scope */
} tim_regs_t;

#define TIM2 ((tim_regs_t *)TIM2_BASE)
#define TIM3 ((tim_regs_t *)TIM3_BASE)
#define TIM4 ((tim_regs_t *)TIM4_BASE)

/* TIMx_CR1 */

#define TIM_CR1_CEN_POS     0U
#define TIM_CR1_CEN_MSK     (1UL << TIM_CR1_CEN_POS)
#define TIM_CR1_UDIS_POS    1U
#define TIM_CR1_UDIS_MSK    (1UL << TIM_CR1_UDIS_POS)
#define TIM_CR1_URS_POS     2U /* 1: only an overflow/underflow sets UIF, UG does not */
#define TIM_CR1_URS_MSK     (1UL << TIM_CR1_URS_POS)
#define TIM_CR1_OPM_POS     3U
#define TIM_CR1_OPM_MSK     (1UL << TIM_CR1_OPM_POS)
#define TIM_CR1_DIR_POS     4U /* read-only in center-aligned and encoder modes */
#define TIM_CR1_DIR_MSK     (1UL << TIM_CR1_DIR_POS)
#define TIM_CR1_DIR_UP      0UL
#define TIM_CR1_DIR_DOWN    1UL
#define TIM_CR1_CMS_POS     5U /* EDGE -> CENTERx only while CEN = 0 */
#define TIM_CR1_CMS_MSK     (0x3UL << TIM_CR1_CMS_POS)
#define TIM_CR1_CMS_EDGE    0UL
#define TIM_CR1_CMS_CENTER1 1UL /* CCxIF set while counting down */
#define TIM_CR1_CMS_CENTER2 2UL /* CCxIF set while counting up */
#define TIM_CR1_CMS_CENTER3 3UL /* CCxIF set both ways */
#define TIM_CR1_ARPE_POS    7U
#define TIM_CR1_ARPE_MSK    (1UL << TIM_CR1_ARPE_POS)
#define TIM_CR1_CKD_POS     8U /* tDTS for the input filters */
#define TIM_CR1_CKD_MSK     (0x3UL << TIM_CR1_CKD_POS)
#define TIM_CR1_CKD_DIV1    0UL
#define TIM_CR1_CKD_DIV2    1UL
#define TIM_CR1_CKD_DIV4    2UL

/* TIMx_SMCR */

#define TIM_SMCR_SMS_POS      0U
#define TIM_SMCR_SMS_MSK      (0x7UL << TIM_SMCR_SMS_POS)
#define TIM_SMCR_SMS_DISABLED 0UL
#define TIM_SMCR_SMS_ENCODER1 1UL
#define TIM_SMCR_SMS_ENCODER2 2UL
#define TIM_SMCR_SMS_ENCODER3 3UL /* counts on TI1 and TI2 edges */
#define TIM_SMCR_SMS_RESET    4UL /* trigger edge reinitialises the counter */
#define TIM_SMCR_TS_POS       4U  /* change only while SMS = DISABLED */
#define TIM_SMCR_TS_MSK       (0x7UL << TIM_SMCR_TS_POS)
#define TIM_SMCR_TS_TI1FP1    5UL
#define TIM_SMCR_TS_TI2FP2    6UL

/* TIMx_DIER */

#define TIM_DIER_UIE_POS   0U
#define TIM_DIER_UIE_MSK   (1UL << TIM_DIER_UIE_POS)
#define TIM_DIER_CC1IE_POS 1U
#define TIM_DIER_CC1IE_MSK (1UL << TIM_DIER_CC1IE_POS)
#define TIM_DIER_CC2IE_POS 2U
#define TIM_DIER_CC2IE_MSK (1UL << TIM_DIER_CC2IE_POS)
#define TIM_DIER_CC3IE_POS 3U
#define TIM_DIER_CC3IE_MSK (1UL << TIM_DIER_CC3IE_POS)
#define TIM_DIER_CC4IE_POS 4U
#define TIM_DIER_CC4IE_MSK (1UL << TIM_DIER_CC4IE_POS)

/* TIMx_SR */

#define TIM_SR_UIF_POS   0U
#define TIM_SR_UIF_MSK   (1UL << TIM_SR_UIF_POS)
#define TIM_SR_CC1IF_POS 1U /* input: also cleared by reading CCR1 */
#define TIM_SR_CC1IF_MSK (1UL << TIM_SR_CC1IF_POS)
#define TIM_SR_CC2IF_POS 2U /* input: also cleared by reading CCR2 */
#define TIM_SR_CC2IF_MSK (1UL << TIM_SR_CC2IF_POS)
#define TIM_SR_CC3IF_POS 3U /* input: also cleared by reading CCR3 */
#define TIM_SR_CC3IF_MSK (1UL << TIM_SR_CC3IF_POS)
#define TIM_SR_CC4IF_POS 4U /* input: also cleared by reading CCR4 */
#define TIM_SR_CC4IF_MSK (1UL << TIM_SR_CC4IF_POS)
#define TIM_SR_CC1OF_POS 9U
#define TIM_SR_CC1OF_MSK (1UL << TIM_SR_CC1OF_POS)
#define TIM_SR_CC2OF_POS 10U
#define TIM_SR_CC2OF_MSK (1UL << TIM_SR_CC2OF_POS)
#define TIM_SR_CC3OF_POS 11U
#define TIM_SR_CC3OF_MSK (1UL << TIM_SR_CC3OF_POS)
#define TIM_SR_CC4OF_POS 12U
#define TIM_SR_CC4OF_MSK (1UL << TIM_SR_CC4OF_POS)

/* TIMx_EGR */

#define TIM_EGR_UG_POS   0U /* reloads PSC/ARR/CCRx, clears CNT; sets UIF unless URS = 1 */
#define TIM_EGR_UG_MSK   (1UL << TIM_EGR_UG_POS)
#define TIM_EGR_CC1G_POS 1U
#define TIM_EGR_CC1G_MSK (1UL << TIM_EGR_CC1G_POS)
#define TIM_EGR_CC2G_POS 2U
#define TIM_EGR_CC2G_MSK (1UL << TIM_EGR_CC2G_POS)
#define TIM_EGR_CC3G_POS 3U
#define TIM_EGR_CC3G_MSK (1UL << TIM_EGR_CC3G_POS)
#define TIM_EGR_CC4G_POS 4U
#define TIM_EGR_CC4G_MSK (1UL << TIM_EGR_CC4G_POS)

/* TIMx_CCMR1 */

#define TIM_CCMR1_CC1S_POS   0U /* write only while CC1E = 0 */
#define TIM_CCMR1_CC1S_MSK   (0x3UL << TIM_CCMR1_CC1S_POS)
#define TIM_CCMR1_OC1PE_POS  3U /* CC1S = OUTPUT; required in PWM modes */
#define TIM_CCMR1_OC1PE_MSK  (1UL << TIM_CCMR1_OC1PE_POS)
#define TIM_CCMR1_OC1M_POS   4U /* CC1S = OUTPUT */
#define TIM_CCMR1_OC1M_MSK   (0x7UL << TIM_CCMR1_OC1M_POS)
#define TIM_CCMR1_IC1PSC_POS 2U /* CC1S = IN_* */
#define TIM_CCMR1_IC1PSC_MSK (0x3UL << TIM_CCMR1_IC1PSC_POS)
#define TIM_CCMR1_IC1F_POS   4U /* CC1S = IN_* */
#define TIM_CCMR1_IC1F_MSK   (0xFUL << TIM_CCMR1_IC1F_POS)
#define TIM_CCMR1_CC2S_POS   8U /* write only while CC2E = 0 */
#define TIM_CCMR1_CC2S_MSK   (0x3UL << TIM_CCMR1_CC2S_POS)
#define TIM_CCMR1_OC2PE_POS  11U /* CC2S = OUTPUT; required in PWM modes */
#define TIM_CCMR1_OC2PE_MSK  (1UL << TIM_CCMR1_OC2PE_POS)
#define TIM_CCMR1_OC2M_POS   12U /* CC2S = OUTPUT */
#define TIM_CCMR1_OC2M_MSK   (0x7UL << TIM_CCMR1_OC2M_POS)
#define TIM_CCMR1_IC2PSC_POS 10U /* CC2S = IN_* */
#define TIM_CCMR1_IC2PSC_MSK (0x3UL << TIM_CCMR1_IC2PSC_POS)
#define TIM_CCMR1_IC2F_POS   12U /* CC2S = IN_* */
#define TIM_CCMR1_IC2F_MSK   (0xFUL << TIM_CCMR1_IC2F_POS)

/* TIMx_CCMR2 */

#define TIM_CCMR2_CC3S_POS   0U /* write only while CC3E = 0 */
#define TIM_CCMR2_CC3S_MSK   (0x3UL << TIM_CCMR2_CC3S_POS)
#define TIM_CCMR2_OC3PE_POS  3U /* CC3S = OUTPUT; required in PWM modes */
#define TIM_CCMR2_OC3PE_MSK  (1UL << TIM_CCMR2_OC3PE_POS)
#define TIM_CCMR2_OC3M_POS   4U /* CC3S = OUTPUT */
#define TIM_CCMR2_OC3M_MSK   (0x7UL << TIM_CCMR2_OC3M_POS)
#define TIM_CCMR2_IC3PSC_POS 2U /* CC3S = IN_* */
#define TIM_CCMR2_IC3PSC_MSK (0x3UL << TIM_CCMR2_IC3PSC_POS)
#define TIM_CCMR2_IC3F_POS   4U /* CC3S = IN_* */
#define TIM_CCMR2_IC3F_MSK   (0xFUL << TIM_CCMR2_IC3F_POS)
#define TIM_CCMR2_CC4S_POS   8U /* write only while CC4E = 0 */
#define TIM_CCMR2_CC4S_MSK   (0x3UL << TIM_CCMR2_CC4S_POS)
#define TIM_CCMR2_OC4PE_POS  11U /* CC4S = OUTPUT; required in PWM modes */
#define TIM_CCMR2_OC4PE_MSK  (1UL << TIM_CCMR2_OC4PE_POS)
#define TIM_CCMR2_OC4M_POS   12U /* CC4S = OUTPUT */
#define TIM_CCMR2_OC4M_MSK   (0x7UL << TIM_CCMR2_OC4M_POS)
#define TIM_CCMR2_IC4PSC_POS 10U /* CC4S = IN_* */
#define TIM_CCMR2_IC4PSC_MSK (0x3UL << TIM_CCMR2_IC4PSC_POS)
#define TIM_CCMR2_IC4F_POS   12U /* CC4S = IN_* */
#define TIM_CCMR2_IC4F_MSK   (0xFUL << TIM_CCMR2_IC4F_POS)

/* TIMx_CCMR1 / TIMx_CCMR2 CCyS, OCyM, ICyPSC, ICyF values */

#define TIM_CCMR1_CCS_OUTPUT      0UL
#define TIM_CCMR1_CCS_IN_DIRECT   1UL /* IC1 on TI1, IC2 on TI2, IC3 on TI3, IC4 on TI4 */
#define TIM_CCMR1_CCS_IN_INDIRECT 2UL /* IC1 on TI2, IC2 on TI1, IC3 on TI4, IC4 on TI3 */

#define TIM_CCMR1_OCM_FROZEN         0UL
#define TIM_CCMR1_OCM_ACTIVE         1UL /* OCyREF high on match */
#define TIM_CCMR1_OCM_INACTIVE       2UL /* OCyREF low on match */
#define TIM_CCMR1_OCM_TOGGLE         3UL
#define TIM_CCMR1_OCM_FORCE_INACTIVE 4UL
#define TIM_CCMR1_OCM_FORCE_ACTIVE   5UL
#define TIM_CCMR1_OCM_PWM1           6UL /* upcounting: active while CNT < CCRy */
#define TIM_CCMR1_OCM_PWM2           7UL /* upcounting: inactive while CNT < CCRy */

#define TIM_CCMR1_ICPSC_DIV1 0UL
#define TIM_CCMR1_ICPSC_DIV2 1UL
#define TIM_CCMR1_ICPSC_DIV4 2UL
#define TIM_CCMR1_ICPSC_DIV8 3UL

#define TIM_CCMR1_ICF_NONE         0UL /* sampled at fDTS */
#define TIM_CCMR1_ICF_CK_INT_N2    1UL
#define TIM_CCMR1_ICF_CK_INT_N4    2UL
#define TIM_CCMR1_ICF_CK_INT_N8    3UL
#define TIM_CCMR1_ICF_DTS_DIV2_N6  4UL
#define TIM_CCMR1_ICF_DTS_DIV2_N8  5UL
#define TIM_CCMR1_ICF_DTS_DIV4_N6  6UL
#define TIM_CCMR1_ICF_DTS_DIV4_N8  7UL
#define TIM_CCMR1_ICF_DTS_DIV8_N6  8UL
#define TIM_CCMR1_ICF_DTS_DIV8_N8  9UL
#define TIM_CCMR1_ICF_DTS_DIV16_N5 10UL
#define TIM_CCMR1_ICF_DTS_DIV16_N6 11UL
#define TIM_CCMR1_ICF_DTS_DIV16_N8 12UL
#define TIM_CCMR1_ICF_DTS_DIV32_N5 13UL
#define TIM_CCMR1_ICF_DTS_DIV32_N6 14UL
#define TIM_CCMR1_ICF_DTS_DIV32_N8 15UL

/* TIMx_CCER */

#define TIM_CCER_CC1E_POS 0U
#define TIM_CCER_CC1E_MSK (1UL << TIM_CCER_CC1E_POS)
#define TIM_CCER_CC1P_POS 1U /* output: 1 = active low; input: 1 = falling edge */
#define TIM_CCER_CC1P_MSK (1UL << TIM_CCER_CC1P_POS)
#define TIM_CCER_CC2E_POS 4U
#define TIM_CCER_CC2E_MSK (1UL << TIM_CCER_CC2E_POS)
#define TIM_CCER_CC2P_POS 5U /* output: 1 = active low; input: 1 = falling edge */
#define TIM_CCER_CC2P_MSK (1UL << TIM_CCER_CC2P_POS)
#define TIM_CCER_CC3E_POS 8U
#define TIM_CCER_CC3E_MSK (1UL << TIM_CCER_CC3E_POS)
#define TIM_CCER_CC3P_POS 9U /* output: 1 = active low; input: 1 = falling edge */
#define TIM_CCER_CC3P_MSK (1UL << TIM_CCER_CC3P_POS)
#define TIM_CCER_CC4E_POS 12U
#define TIM_CCER_CC4E_MSK (1UL << TIM_CCER_CC4E_POS)
#define TIM_CCER_CC4P_POS 13U /* output: 1 = active low; input: 1 = falling edge */
#define TIM_CCER_CC4P_MSK (1UL << TIM_CCER_CC4P_POS)

/* TIMx_CNT */

#define TIM_CNT_CNT_POS 0U
#define TIM_CNT_CNT_MSK (0xFFFFUL << TIM_CNT_CNT_POS)

/* TIMx_PSC */

#define TIM_PSC_PSC_POS 0U /* counter clock = CK_PSC / (PSC + 1) */
#define TIM_PSC_PSC_MSK (0xFFFFUL << TIM_PSC_PSC_POS)

/* TIMx_ARR */

#define TIM_ARR_ARR_POS 0U /* the counter does not run while ARR = 0 */
#define TIM_ARR_ARR_MSK (0xFFFFUL << TIM_ARR_ARR_POS)

/* TIMx_CCR1 */

#define TIM_CCR1_CCR1_POS 0U /* read-only while CC1S = IN_* */
#define TIM_CCR1_CCR1_MSK (0xFFFFUL << TIM_CCR1_CCR1_POS)

/* TIMx_CCR2 */

#define TIM_CCR2_CCR2_POS 0U /* read-only while CC2S = IN_* */
#define TIM_CCR2_CCR2_MSK (0xFFFFUL << TIM_CCR2_CCR2_POS)

/* TIMx_CCR3 */

#define TIM_CCR3_CCR3_POS 0U /* read-only while CC3S = IN_* */
#define TIM_CCR3_CCR3_MSK (0xFFFFUL << TIM_CCR3_CCR3_POS)

/* TIMx_CCR4 */

#define TIM_CCR4_CCR4_POS 0U /* read-only while CC4S = IN_* */
#define TIM_CCR4_CCR4_MSK (0xFFFFUL << TIM_CCR4_CCR4_POS)

#endif /* CHIP_HARDWARE_TIM_REGS_H */
