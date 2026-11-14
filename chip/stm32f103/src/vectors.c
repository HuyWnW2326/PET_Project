/* chip/stm32f103/src/vectors.c */

#include <stdint.h>

#include "arch/irq.h"
#include "chip/chip.h"
#include "chip/irq.h"

extern uint32_t _estack[];
extern void Reset_Handler(void);

void Default_Handler(void)
{
    for (;;)
    {
    }
}

#define WEAK_ALIAS(target) __attribute__((weak, alias(#target)))
#define ISR_VECTOR_SECTION __attribute__((section(".isr_vector"), used))

void NMI_Handler(void) WEAK_ALIAS(Default_Handler);
void HardFault_Handler(void) WEAK_ALIAS(Default_Handler);
void MemManage_Handler(void) WEAK_ALIAS(Default_Handler);
void BusFault_Handler(void) WEAK_ALIAS(Default_Handler);
void UsageFault_Handler(void) WEAK_ALIAS(Default_Handler);
void SVC_Handler(void) WEAK_ALIAS(Default_Handler);
void DebugMon_Handler(void) WEAK_ALIAS(Default_Handler);
void PendSV_Handler(void) WEAK_ALIAS(Default_Handler);
void SysTick_Handler(void);

static const void *const g_vectors[16 + CHIP_NIRQS] ISR_VECTOR_SECTION = {
    _estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0,
    0,
    0,
    0, /* reserved */
    SVC_Handler,
    DebugMon_Handler,
    0, /* reserved */
    PendSV_Handler,
    SysTick_Handler,
    [16 + IRQ_WWDG]           = irq_common_handler,
    [16 + IRQ_PVD]            = irq_common_handler,
    [16 + IRQ_TAMPER]         = irq_common_handler,
    [16 + IRQ_RTC]            = irq_common_handler,
    [16 + IRQ_FLASH]          = irq_common_handler,
    [16 + IRQ_RCC]            = irq_common_handler,
    [16 + IRQ_EXTI0]          = irq_common_handler,
    [16 + IRQ_EXTI1]          = irq_common_handler,
    [16 + IRQ_EXTI2]          = irq_common_handler,
    [16 + IRQ_EXTI3]          = irq_common_handler,
    [16 + IRQ_EXTI4]          = irq_common_handler,
    [16 + IRQ_DMA1_CHANNEL1]  = irq_common_handler,
    [16 + IRQ_DMA1_CHANNEL2]  = irq_common_handler,
    [16 + IRQ_DMA1_CHANNEL3]  = irq_common_handler,
    [16 + IRQ_DMA1_CHANNEL4]  = irq_common_handler,
    [16 + IRQ_DMA1_CHANNEL5]  = irq_common_handler,
    [16 + IRQ_DMA1_CHANNEL6]  = irq_common_handler,
    [16 + IRQ_DMA1_CHANNEL7]  = irq_common_handler,
    [16 + IRQ_ADC1_2]         = irq_common_handler,
    [16 + IRQ_USB_HP_CAN_TX]  = irq_common_handler,
    [16 + IRQ_USB_LP_CAN_RX0] = irq_common_handler,
    [16 + IRQ_CAN_RX1]        = irq_common_handler,
    [16 + IRQ_CAN_SCE]        = irq_common_handler,
    [16 + IRQ_EXTI9_5]        = irq_common_handler,
    [16 + IRQ_TIM1_BRK]       = irq_common_handler,
    [16 + IRQ_TIM1_UP]        = irq_common_handler,
    [16 + IRQ_TIM1_TRG_COM]   = irq_common_handler,
    [16 + IRQ_TIM1_CC]        = irq_common_handler,
    [16 + IRQ_TIM2]           = irq_common_handler,
    [16 + IRQ_TIM3]           = irq_common_handler,
    [16 + IRQ_TIM4]           = irq_common_handler,
    [16 + IRQ_I2C1_EV]        = irq_common_handler,
    [16 + IRQ_I2C1_ER]        = irq_common_handler,
    [16 + IRQ_I2C2_EV]        = irq_common_handler,
    [16 + IRQ_I2C2_ER]        = irq_common_handler,
    [16 + IRQ_SPI1]           = irq_common_handler,
    [16 + IRQ_SPI2]           = irq_common_handler,
    [16 + IRQ_USART1]         = irq_common_handler,
    [16 + IRQ_USART2]         = irq_common_handler,
    [16 + IRQ_USART3]         = irq_common_handler,
    [16 + IRQ_EXTI15_10]      = irq_common_handler,
    [16 + IRQ_RTCALARM]       = irq_common_handler,
    [16 + IRQ_USBWAKEUP]      = irq_common_handler,
};
