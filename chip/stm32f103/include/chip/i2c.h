/* chip/stm32f103/include/chip/i2c.h */

#ifndef CHIP_I2C_H
#define CHIP_I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "chip/hardware/i2c_regs.h"

/* 7-bit master, polling or interrupt + DMA. addr: 7-bit address, not shifted (0x68, not 0xD0). */

typedef enum
{
    I2C_ID_1,
    I2C_ID_2
} i2c_id_t;

/* speed: standard mode up to 88 kHz, fast mode above 100 kHz up to 400 kHz; 88..100 kHz is
 * refused (repeated-start setup time violated). SCL never runs faster than speed.
 * duty: I2C_CCR_DUTY_*, fast mode only. Example, 400 kHz:
 *   {.speed = 400000, .duty = I2C_CCR_DUTY_2} */
typedef struct
{
    uint32_t speed; /* Hz */
    uint32_t duty;
    bool dmaen;     /* DMA reception on DMA_CH_I2Cx_RX; needed by i2c_read_start() with rlen >= 2 */
} i2c_cfg_t;

/* Runs in interrupt context; ret is what the polling call would return. */
typedef void (*i2c_cb_t)(i2c_id_t id, int ret, void *arg);

/* Enable the instance clock and, on the first call, both vectors; clear the bus by driving SCL and
 * SDA as open-drain outputs (up to 9 SCL pulses, then START and STOP), hand the pins to the
 * peripheral and enable it. Call it again to recover after -ERR_BUSY. It reconfigures pins: never
 * concurrently with another gpio_config() on the same port. */
int i2c_config(i2c_id_t id, const i2c_cfg_t *cfg); /* -ERR_INVAL speed; -ERR_BUSY bus stuck */

/* Drop a transfer, disable and reset the instance, stop its clock, release its pins, vectors
 * and DMA channel. */
void i2c_deinit(i2c_id_t id);

/* START, address + write, len bytes, STOP. len = 0 sends only the address: a device probe.
 * Not reentrant: one context owns an instance. */
int i2c_write(i2c_id_t id, uint8_t addr, const void *buf, size_t len);

/* Write wlen bytes (none when wlen = 0), repeated START, read rlen >= 1 bytes, STOP.
 * Typical register read: i2c_read(id, addr, &reg, 1, data, n). Not reentrant. */
int i2c_read(i2c_id_t id, uint8_t addr, const void *wbuf, size_t wlen, void *rbuf, size_t rlen);

/* Same transfers by interrupt and DMA: return at once, then cb(id, ret, arg). -ERR_BUSY while a
 * transfer runs or the bus is busy, and cb is not called. Buffers stay untouched until cb. */
int i2c_write_start(i2c_id_t id, uint8_t addr, const void *buf, size_t len, i2c_cb_t cb, void *arg);
int i2c_read_start(i2c_id_t id, uint8_t addr, const void *wbuf, size_t wlen, void *rbuf,
                   size_t rlen, i2c_cb_t cb, void *arg);

/* Drop the transfer in progress without calling cb and reset the peripheral: the caller's timeout
 * ran out. Then -ERR_BUSY from the next start means: call i2c_config(). */
void i2c_stop(i2c_id_t id);

/* Errors of i2c_write() and i2c_read(): -ERR_NODEV address not acknowledged; -ERR_IO data byte
 * not acknowledged, bus error or arbitration lost; -ERR_TIMEOUT a flag never came; -ERR_BUSY
 * bus busy before the START. After -ERR_IO (bus error, arbitration) and -ERR_TIMEOUT the
 * peripheral has been reset and reprogrammed; after -ERR_BUSY call i2c_config(). */

#endif /* CHIP_I2C_H */
