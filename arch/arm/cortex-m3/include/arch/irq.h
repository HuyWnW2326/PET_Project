/* arch/arm/cortex-m3/include/arch/irq.h */

#ifndef ARCH_IRQ_H
#define ARCH_IRQ_H

/* Software dispatch of external interrupts; irq: IRQ_<NAME>. */
typedef int (*irq_handler_t)(int irq, void *arg);

/* Empty the handler table. Call once, before any irq_attach(). */
void irq_init(void);

/* Register a handler and the argument passed back to it. Does not enable the interrupt. */
int irq_attach(int irq, irq_handler_t handler, void *arg); /* -ERR_BUSY if already attached */
void irq_detach(int irq);

/* Entry point of every external interrupt vector. */
void irq_common_handler(void);

/* Called around each dispatched handler; empty weak defaults, overridden by an RTOS port. */
void irq_enter_hook(void);
void irq_exit_hook(void);

#endif /* ARCH_IRQ_H */
