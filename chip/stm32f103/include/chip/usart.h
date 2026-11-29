/* chip/stm32f103/include/chip/usart.h */

#ifndef CHIP_USART_H
#define CHIP_USART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "chip/hardware/usart_regs.h"

/* Asynchronous, polling only. */

typedef enum
{
    USART_ID_1,
    USART_ID_2,
    USART_ID_3
} usart_id_t;

/* m: USART_CR1_M_*, ps: USART_CR1_PS_*, stop: USART_CR2_STOP_*. Parity takes the MSB of the
 * frame: 8 data bits with parity need USART_CR1_M_9BIT; 9 data bits without parity are not
 * supported. Example, 115200 8N1:
 *   {.baud = 115200, .m = USART_CR1_M_8BIT, .stop = USART_CR2_STOP_1, .te = true, .re = true} */
typedef struct
{
    uint32_t baud; /* bit/s */
    uint32_t m;
    bool pce;
    uint32_t ps;
    uint32_t stop;
    bool te;
    bool re;
} usart_cfg_t;

/* Enable the instance clock, apply cfg, then configure the TX pin (te) and the RX pin (re).
 * Call while the instance is idle. */
int usart_config(usart_id_t id, const usart_cfg_t *cfg); /* -ERR_INVAL if baud is unreachable */

/* Wait until the last byte has left the pin, reset and stop the instance, release its pins. */
void usart_deinit(usart_id_t id);

/* Return once the last byte is in the data register; it may still be on the wire. */
int usart_write(usart_id_t id, const void *buf, size_t len); /* -ERR_TIMEOUT if TXE stays 0 */

/* Wait about four frame times for a byte. The byte is stored even when an error flag was set. */
int usart_read(usart_id_t id, uint8_t *byte); /* -ERR_IO on ORE/NE/FE/PE; -ERR_TIMEOUT */

/* True when a received byte is waiting; never blocks. */
bool usart_get_rxne(usart_id_t id);

#endif /* CHIP_USART_H */
