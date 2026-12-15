/* chip/stm32f103/include/chip/usart.h */

#ifndef CHIP_USART_H
#define CHIP_USART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "chip/hardware/usart_regs.h"

/* Asynchronous: polling, RX by interrupt into a ring buffer, TX by DMA. */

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
    bool dmat; /* TX by DMA on DMA_CH_USARTx_TX; needs te */
} usart_cfg_t;

typedef enum
{
    USART_EVT_RX, /* one or more bytes stored in the ring */
    USART_EVT_TX  /* DMA transfer ended: the buffer is free */
} usart_evt_t;

/* Runs in interrupt context. */
typedef void (*usart_cb_t)(usart_id_t id, usart_evt_t evt, void *arg);

typedef struct
{
    uint32_t lost; /* ring full or overrun */
    uint32_t bad;  /* NE, FE or PE: byte dropped */
} usart_rx_stats_t;

/* Enable the instance clock, apply cfg, then configure the TX pin (te) and the RX pin (re).
 * The first call also enables the instance vector. Call while the instance is idle. */
int usart_config(usart_id_t id, const usart_cfg_t *cfg); /* -ERR_INVAL if baud is unreachable */

/* Stop reception and DMA transmission, wait until the last byte has left the pin, reset and
 * stop the instance, release its pins, the vector and the DMA channel. */
void usart_deinit(usart_id_t id);

/* Return once the last byte is in the data register; it may still be on the wire. */
int usart_write(usart_id_t id, const void *buf, size_t len); /* -ERR_TIMEOUT if TXE stays 0 */

/* Wait about four frame times for a byte. The byte is stored even when an error flag was set. */
int usart_read(usart_id_t id, uint8_t *byte); /* -ERR_IO on ORE/NE/FE/PE; -ERR_TIMEOUT */

/* True when a received byte is waiting; never blocks. */
bool usart_get_rxne(usart_id_t id);

/* Receive by interrupt into buf; size is a power of two, at least 2. usart_read() is not
 * allowed until usart_rx_stop(). */
void usart_rx_start(usart_id_t id, uint8_t *buf, size_t size);
void usart_rx_stop(usart_id_t id);

/* Copy up to len received bytes; never blocks. One consumer per instance. */
size_t usart_rx_read(usart_id_t id, uint8_t *buf, size_t len);
void usart_rx_get_stats(usart_id_t id, usart_rx_stats_t *stats);

/* Send len (1..0xFFFF) bytes by DMA; buf stays untouched until USART_EVT_TX. */
int usart_tx_start(usart_id_t id, const void *buf, size_t len); /* -ERR_BUSY if one runs */
bool usart_tx_busy(usart_id_t id);

int usart_attach(usart_id_t id, usart_evt_t evt, usart_cb_t cb, void *arg); /* -ERR_BUSY */
void usart_detach(usart_id_t id, usart_evt_t evt);

#endif /* CHIP_USART_H */
