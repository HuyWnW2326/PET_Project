/* chip/stm32f103/include/chip/gpio.h */

#ifndef CHIP_GPIO_H
#define CHIP_GPIO_H

#include <stdbool.h>
#include <stdint.h>

/* cfgset: one pin in 16 bits
 *
 *  bit:  15 | 14 13 | 12 11 | 10 |  9  8 |  7 |  6  5  4 |  3  2  1  0
 *       ----+-------+-------+----+-------+----+----------+------------
 *         O |  CNF  | MODE  |  0 |  R  F |  V |   PORT   |    PIN
 *         |     |      |            |  |    |      |           |
 *         |     |      |            |  |    |      |           +-- 0..15
 *         |     |      |            |  |    |      +-------------- 0=A 1=B 2=C 3=D
 *         |     |      |            |  |    +--------------------- output: initial level;
 *         |     |      |            |  |                           input with CNF=10: 1 = pull-up
 *         |     |      |            |  +-------------------------- input: EXTI falling edge
 *         |     |      |            +----------------------------- input: EXTI rising edge
 *         |     |      +------------------------------------------ 00 input; output 01=10 MHz,
 *         |     |                                                  10=2 MHz, 11=50 MHz
 *         |     +------------------------------------------------- CNFy; meaning depends on O
 *         +------------------------------------------------------- 1 = input, 0 = output or AF
 *
 * Example, Blue Pill LED (PC13, active low, off):
 *   GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_SET |
 *   GPIO_CFG_PORTC | GPIO_CFG_PIN13
 */

/* O: direction */
#define GPIO_CFG_INPUT  (1UL << 15)
#define GPIO_CFG_OUTPUT (0UL) /* output or alternate function, told apart by CNF */

/* CNF with GPIO_CFG_INPUT */
#define GPIO_CFG_CNF_ANALOG     (0UL << 13)
#define GPIO_CFG_CNF_INFLOAT    (1UL << 13)
#define GPIO_CFG_CNF_INPULLDOWN (2UL << 13)
#define GPIO_CFG_CNF_INPULLUP   ((2UL << 13) | GPIO_CFG_OUTPUT_SET) /* pull-up is chosen via ODR */

/* CNF with GPIO_CFG_OUTPUT */
#define GPIO_CFG_CNF_OUTPP (0UL << 13) /* general purpose push-pull */
#define GPIO_CFG_CNF_OUTOD (1UL << 13) /* general purpose open-drain */
#define GPIO_CFG_CNF_AFPP  (2UL << 13) /* alternate function push-pull */
#define GPIO_CFG_CNF_AFOD  (3UL << 13) /* alternate function open-drain */

/* MODE: GPIO_CFG_MODE_INPUT with GPIO_CFG_INPUT, an output speed otherwise */
#define GPIO_CFG_MODE_INPUT (0UL << 11)
#define GPIO_CFG_MODE_10MHZ (1UL << 11)
#define GPIO_CFG_MODE_2MHZ  (2UL << 11)
#define GPIO_CFG_MODE_50MHZ (3UL << 11)

/* R, F: EXTI line PIN on the rising / falling edge. Digital input only; gpio_config() routes
 * the line and selects the edges, exti_attach() unmasks it. */
#define GPIO_CFG_EXTI_RISING  (1UL << 9)
#define GPIO_CFG_EXTI_FALLING (1UL << 8)
#define GPIO_CFG_EXTI_BOTH    (GPIO_CFG_EXTI_RISING | GPIO_CFG_EXTI_FALLING)

/* V: initial output level (1 = high) */
#define GPIO_CFG_OUTPUT_SET   (1UL << 7)
#define GPIO_CFG_OUTPUT_CLEAR (0UL)

/* PORT */
#define GPIO_CFG_PORTA (0UL << 4)
#define GPIO_CFG_PORTB (1UL << 4)
#define GPIO_CFG_PORTC (2UL << 4)
#define GPIO_CFG_PORTD (3UL << 4)

/* PIN */
#define GPIO_CFG_PIN0  (0UL)
#define GPIO_CFG_PIN1  (1UL)
#define GPIO_CFG_PIN2  (2UL)
#define GPIO_CFG_PIN3  (3UL)
#define GPIO_CFG_PIN4  (4UL)
#define GPIO_CFG_PIN5  (5UL)
#define GPIO_CFG_PIN6  (6UL)
#define GPIO_CFG_PIN7  (7UL)
#define GPIO_CFG_PIN8  (8UL)
#define GPIO_CFG_PIN9  (9UL)
#define GPIO_CFG_PIN10 (10UL)
#define GPIO_CFG_PIN11 (11UL)
#define GPIO_CFG_PIN12 (12UL)
#define GPIO_CFG_PIN13 (13UL)
#define GPIO_CFG_PIN14 (14UL)
#define GPIO_CFG_PIN15 (15UL)

/* Field positions, for code that decodes or adjusts a cfgset */
#define GPIO_CFG_PIN_MSK  0xFUL
#define GPIO_CFG_PORT_POS 4U
#define GPIO_CFG_PORT_MSK (0x7UL << GPIO_CFG_PORT_POS)
#define GPIO_CFG_MODE_POS 11U
#define GPIO_CFG_MODE_MSK (0x3UL << GPIO_CFG_MODE_POS)
#define GPIO_CFG_CNF_POS  13U
#define GPIO_CFG_CNF_MSK  (0x3UL << GPIO_CFG_CNF_POS)

/* Replace the MODE field (output speed) and keep port, pin and function, e.g. to slow down a
 * pin taken from chip/pinmap.h: GPIO_CFG_SET_MODE(GPIO_TIM3_CH1OUT, GPIO_CFG_MODE_2MHZ). */
#define GPIO_CFG_SET_MODE(cfgset, mode) (((cfgset) & ~GPIO_CFG_MODE_MSK) | (mode))

/* Port clock, initial level (V), mode, then EXTI routing and edges (R, F). Call at
 * initialisation: not safe against a concurrent configuration of the same half-port. */
void gpio_config(uint32_t cfgset);

/* Return the pin to its reset state (input floating, ODR bit 0) and clear the edges of its EXTI
 * line if the line is routed to this port. Uses PORT and PIN only. */
void gpio_deinit(uint32_t cfgset);

/* Set or clear an output pin in one atomic BSRR write. Uses PORT and PIN only. */
void gpio_write(uint32_t cfgset, bool level);

/* Level present on the pin (IDR), whatever the pin mode. Uses PORT and PIN only. */
bool gpio_read(uint32_t cfgset);

/* Invert an output pin: reads ODR, then one BSRR write touching only this pin. Uses PORT and
 * PIN only. */
void gpio_toggle(uint32_t cfgset);

#endif /* CHIP_GPIO_H */
