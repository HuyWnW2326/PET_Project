/* chip/stm32f103/include/chip/dma.h */

#ifndef CHIP_DMA_H
#define CHIP_DMA_H

#include <stdbool.h>
#include <stdint.h>

#include "chip/hardware/dma_regs.h"

/* DMA1 channels. */

typedef enum
{
    DMA_CH_1,
    DMA_CH_2,
    DMA_CH_3,
    DMA_CH_4,
    DMA_CH_5,
    DMA_CH_6,
    DMA_CH_7
} dma_ch_t;

/* Channel of each request. Requests on one channel are ORed: enable only one at a time. */
#define DMA_CH_ADC1      DMA_CH_1
#define DMA_CH_SPI1_RX   DMA_CH_2
#define DMA_CH_SPI1_TX   DMA_CH_3
#define DMA_CH_SPI2_RX   DMA_CH_4
#define DMA_CH_SPI2_TX   DMA_CH_5
#define DMA_CH_USART1_TX DMA_CH_4
#define DMA_CH_USART1_RX DMA_CH_5
#define DMA_CH_USART2_RX DMA_CH_6
#define DMA_CH_USART2_TX DMA_CH_7
#define DMA_CH_USART3_TX DMA_CH_2
#define DMA_CH_USART3_RX DMA_CH_3
#define DMA_CH_I2C1_TX   DMA_CH_6
#define DMA_CH_I2C1_RX   DMA_CH_7
#define DMA_CH_I2C2_TX   DMA_CH_4
#define DMA_CH_I2C2_RX   DMA_CH_5

/* 1 << evt is the CCR enable bit and the flag in the channel's ISR/IFCR group. */
typedef enum
{
    DMA_EVT_TC = 1,
    DMA_EVT_HT = 2,
    DMA_EVT_TE = 3 /* the hardware has already cleared EN */
} dma_evt_t;

/* Runs in interrupt context; the event flag is already cleared. */
typedef void (*dma_cb_t)(dma_ch_t ch, dma_evt_t evt, void *arg);

/* dir: DMA_CCR_DIR_*, psize: DMA_CCR_PSIZE_*, msize: DMA_CCR_MSIZE_*, pl: DMA_CCR_PL_*.
 * With mem2mem, CPAR is the source when dir is FROM_PERIPH; circ is not allowed with it.
 * Example, USART TX from a byte buffer:
 *   {.dir = DMA_CCR_DIR_FROM_MEM, .psize = DMA_CCR_PSIZE_8BIT, .msize = DMA_CCR_MSIZE_8BIT,
 *    .pl = DMA_CCR_PL_MEDIUM, .minc = true} */
typedef struct
{
    uint32_t dir;
    uint32_t psize;
    uint32_t msize;
    uint32_t pl;
    bool pinc;
    bool minc;
    bool circ;
    bool mem2mem;
} dma_cfg_t;

/* Enable the DMA1 clock and, on the first call, the channel vector; write the channel mode,
 * keeping the events attached. Call while the channel is stopped. */
void dma_config(dma_ch_t ch, const dma_cfg_t *cfg);

/* Stop the channel, disable its vector, clear its registers and flags, drop its callbacks; the
 * DMA1 clock stops with the last channel. */
void dma_deinit(dma_ch_t ch);

/* Stop the channel, load the addresses and ndt (1..0xFFFF items), clear its flags and enable
 * it. cpar and cmar are aligned to psize and msize. Safe from any context. */
void dma_start(dma_ch_t ch, uintptr_t cpar, uintptr_t cmar, uint32_t ndt);
void dma_stop(dma_ch_t ch);

/* Items still to transfer. */
uint32_t dma_get_ndt(dma_ch_t ch);

/* Callback and CCR enable bit. Call while the channel is stopped. */
int dma_attach(dma_ch_t ch, dma_evt_t evt, dma_cb_t cb, void *arg); /* -ERR_BUSY if attached */
void dma_detach(dma_ch_t ch, dma_evt_t evt);

/* Polling without interrupts */
bool dma_get_event(dma_ch_t ch, dma_evt_t evt);
void dma_clear_event(dma_ch_t ch, dma_evt_t evt);

#endif /* CHIP_DMA_H */
