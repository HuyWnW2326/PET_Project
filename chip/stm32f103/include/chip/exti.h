/* chip/stm32f103/include/chip/exti.h */

#ifndef CHIP_EXTI_H
#define CHIP_EXTI_H

#include <stdbool.h>
#include <stdint.h>

#include "chip/hardware/afio_regs.h"

/* GPIO lines 0..15, interrupt mode only. The callback runs in interrupt context. */
typedef void (*exti_cb_t)(uint32_t line, void *arg);

/* Attach and enable the 7 EXTI vectors. Call once, after irq_init(). */
void exti_init(void);

/* Line source and edges; called by gpio_config(). exti: AFIO_EXTICR1_EXTI_*. */
void exti_config(uint32_t line, uint32_t exti, bool rising, bool falling);

/* Callback and IMR. Call at initialisation or from one context only. */
int exti_attach(uint32_t line, exti_cb_t cb, void *arg); /* -ERR_BUSY if already attached */
void exti_detach(uint32_t line);

/* Software trigger (SWIER) */
void exti_set_pending(uint32_t line);

#endif /* CHIP_EXTI_H */
