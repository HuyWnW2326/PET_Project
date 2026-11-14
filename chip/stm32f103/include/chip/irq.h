/* chip/stm32f103/include/chip/irq.h */

#ifndef CHIP_IRQ_H
#define CHIP_IRQ_H

typedef enum
{
    IRQ_WWDG           = 0,
    IRQ_PVD            = 1,
    IRQ_TAMPER         = 2,
    IRQ_RTC            = 3,
    IRQ_FLASH          = 4,
    IRQ_RCC            = 5,
    IRQ_EXTI0          = 6,
    IRQ_EXTI1          = 7,
    IRQ_EXTI2          = 8,
    IRQ_EXTI3          = 9,
    IRQ_EXTI4          = 10,
    IRQ_DMA1_CHANNEL1  = 11,
    IRQ_DMA1_CHANNEL2  = 12,
    IRQ_DMA1_CHANNEL3  = 13,
    IRQ_DMA1_CHANNEL4  = 14,
    IRQ_DMA1_CHANNEL5  = 15,
    IRQ_DMA1_CHANNEL6  = 16,
    IRQ_DMA1_CHANNEL7  = 17,
    IRQ_ADC1_2         = 18,
    IRQ_USB_HP_CAN_TX  = 19,
    IRQ_USB_LP_CAN_RX0 = 20,
    IRQ_CAN_RX1        = 21,
    IRQ_CAN_SCE        = 22,
    IRQ_EXTI9_5        = 23,
    IRQ_TIM1_BRK       = 24,
    IRQ_TIM1_UP        = 25,
    IRQ_TIM1_TRG_COM   = 26,
    IRQ_TIM1_CC        = 27,
    IRQ_TIM2           = 28,
    IRQ_TIM3           = 29,
    IRQ_TIM4           = 30,
    IRQ_I2C1_EV        = 31,
    IRQ_I2C1_ER        = 32,
    IRQ_I2C2_EV        = 33,
    IRQ_I2C2_ER        = 34,
    IRQ_SPI1           = 35,
    IRQ_SPI2           = 36,
    IRQ_USART1         = 37,
    IRQ_USART2         = 38,
    IRQ_USART3         = 39,
    IRQ_EXTI15_10      = 40,
    IRQ_RTCALARM       = 41,
    IRQ_USBWAKEUP      = 42
} irq_num_t;

#endif /* CHIP_IRQ_H */
