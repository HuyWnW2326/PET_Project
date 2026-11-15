/* config/config.h */

#ifndef PROJECT_CONFIG_H
#define PROJECT_CONFIG_H

/* Force-included into every source file by the Makefile (-include); never #include it. */

#define CONFIG_HSE_FREQ_HZ  8000000UL  /* 8 MHz crystal */
#define CONFIG_SYSCLK_HZ    72000000UL /* 72 MHz */
#define CONFIG_TICK_RATE_HZ 1000UL     /* 1 ms per tick */

#define CONFIG_ASSERT 1 /* BSP_ASSERT checks on; delete the line for a release build */

/* AFIO_MAPR (RM0008 §9.4.2): value = field value; a missing line keeps the default pins.
 * These values also select the pins in chip/pinmap.h. */
/* #define CONFIG_STM32_SPI1_REMAP   1 */ /* NSS PA15, SCK PB3, MISO PB4, MOSI PB5 */
/* #define CONFIG_STM32_I2C1_REMAP   1 */ /* SCL PB8, SDA PB9 */
/* #define CONFIG_STM32_USART1_REMAP 1 */ /* TX PB6, RX PB7 */
/* #define CONFIG_STM32_TIM1_REMAP   1 */ /* BKIN PA6, CH1N PA7, CH2N PB0, CH3N PB1 */
/* #define CONFIG_STM32_TIM2_REMAP   1 */ /* 1: CH1 PA15 CH2 PB3; 2: CH3 PB10 CH4 PB11; 3: both */
/* #define CONFIG_STM32_TIM3_REMAP   2 */ /* CH1 PB4, CH2 PB5 */
/* #define CONFIG_STM32_CAN_REMAP    2 */ /* RX PB8, TX PB9 */
/* #define CONFIG_STM32_SWJ_CFG      2 */ /* 0 JTAG+SWD, 1 without NJTRST, 2 SWD only (default) */

#endif /* PROJECT_CONFIG_H */
