/* arch/arm/cortex-m3/include/arch/nvic.h */

#ifndef ARCH_NVIC_H
#define ARCH_NVIC_H

#include <stdbool.h>
#include <stdint.h>

void nvic_init(void);
void nvic_enable_irq(int irq);
void nvic_disable_irq(int irq);
void nvic_set_pending(int irq);
void nvic_clear_pending(int irq);
bool nvic_get_pending(int irq);
bool nvic_get_active(int irq);
void nvic_set_priority(int irq, uint8_t priority);
uint8_t nvic_get_priority(int irq);

#endif /* ARCH_NVIC_H */
