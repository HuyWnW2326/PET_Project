/* chip/stm32f103/include/chip/memmap.h */

#ifndef CHIP_MEMMAP_H
#define CHIP_MEMMAP_H

/* RM0008 §3.3 Table 3, STM32F103C8T6 only, project scope only (no RTC, BKP, PWR).
 * Sorted by address, as in the table. */

/* Memory regions */
#define FLASH_MEM_BASE    0x08000000UL
#define SYSTEM_MEM_BASE   0x1FFFF000UL
#define OPTION_BYTES_BASE 0x1FFFF800UL
#define SRAM_MEM_BASE     0x20000000UL

/* Device electronic signature (RM0008 §30) */
#define F_SIZE_BASE 0x1FFFF7E0UL
#define U_ID_BASE   0x1FFFF7E8UL

/* APB1 */
#define TIM2_BASE    0x40000000UL
#define TIM3_BASE    0x40000400UL
#define TIM4_BASE    0x40000800UL
#define WWDG_BASE    0x40002C00UL
#define IWDG_BASE    0x40003000UL
#define SPI2_BASE    0x40003800UL
#define USART2_BASE  0x40004400UL
#define USART3_BASE  0x40004800UL
#define I2C1_BASE    0x40005400UL
#define I2C2_BASE    0x40005800UL
#define USB_BASE     0x40005C00UL
#define USB_PMA_BASE 0x40006000UL /* shared USB/CAN SRAM, 512 bytes */
#define CAN_BASE     0x40006400UL

/* APB2 */
#define AFIO_BASE   0x40010000UL
#define EXTI_BASE   0x40010400UL
#define GPIOA_BASE  0x40010800UL
#define GPIOB_BASE  0x40010C00UL
#define GPIOC_BASE  0x40011000UL
#define GPIOD_BASE  0x40011400UL
#define ADC1_BASE   0x40012400UL
#define ADC2_BASE   0x40012800UL
#define TIM1_BASE   0x40012C00UL
#define SPI1_BASE   0x40013000UL
#define USART1_BASE 0x40013800UL

/* AHB */
#define DMA1_BASE  0x40020000UL
#define RCC_BASE   0x40021000UL
#define FLASH_BASE 0x40022000UL /* Flash memory interface registers, not the memory */
#define CRC_BASE   0x40023000UL

/* Private peripheral bus, ST-specific (RM0008 §31.16) */
#define DBGMCU_BASE 0xE0042000UL

#endif /* CHIP_MEMMAP_H */
