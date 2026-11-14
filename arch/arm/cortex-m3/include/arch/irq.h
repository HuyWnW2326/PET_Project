/* arch/arm/cortex-m3/include/arch/irq.h */

#ifndef ARCH_IRQ_H
#define ARCH_IRQ_H

typedef int (*irq_handler_t)(int irq, void *arg);

void irq_init(void);
int irq_attach(int irq, irq_handler_t handler, void *arg);
void irq_detach(int irq);

void irq_common_handler(void);
void irq_enter_hook(void);
void irq_exit_hook(void);

#endif /* ARCH_IRQ_H */
