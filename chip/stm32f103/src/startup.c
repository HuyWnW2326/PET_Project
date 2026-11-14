/* chip/stm32f103/src/startup.c */

#include <stdint.h>

extern uint32_t _sidata[];
extern uint32_t _sdata[];
extern uint32_t _edata[];
extern uint32_t _sbss[];
extern uint32_t _ebss[];

extern int main(void);

void Reset_Handler(void)
{
    uint32_t *src = _sidata;
    uint32_t *dst;

    for (dst = _sdata; dst < _edata; dst++, src++)
    {
        *dst = *src;
    }

    for (dst = _sbss; dst < _ebss; dst++)
    {
        *dst = 0;
    }

    (void)main();

    for (;;)
    {
    }
}