/* chip/stm32f103/include/chip/i2c.h */

#ifndef CHIP_I2C_H
#define CHIP_I2C_H

#include <stddef.h>
#include <stdint.h>

#include "chip/hardware/i2c_regs.h"

/* 7-bit master, polling only. addr: 7-bit address, not shifted (0x68, not 0xD0). */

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
} i2c_cfg_t;

/* Enable the instance clock, clear the bus by driving SCL and SDA as open-drain outputs (up to
 * 9 SCL pulses, then START and STOP), hand the pins to the peripheral and enable it. Call it
 * again to recover after -ERR_BUSY. It reconfigures pins: never concurrently with another
 * gpio_config() on the same port. */
int i2c_config(i2c_id_t id, const i2c_cfg_t *cfg); /* -ERR_INVAL speed; -ERR_BUSY bus stuck */

/* Disable and reset the instance, stop its clock and release its pins. */
void i2c_deinit(i2c_id_t id);

/* START, address + write, len bytes, STOP. len = 0 sends only the address: a device probe.
 * Not reentrant: one context owns an instance. */
int i2c_write(i2c_id_t id, uint8_t addr, const void *buf, size_t len);

/* Write wlen bytes (none when wlen = 0), repeated START, read rlen >= 1 bytes, STOP.
 * Typical register read: i2c_read(id, addr, &reg, 1, data, n). Not reentrant. */
int i2c_read(i2c_id_t id, uint8_t addr, const void *wbuf, size_t wlen, void *rbuf, size_t rlen);

/* Errors of i2c_write() and i2c_read(): -ERR_NODEV address not acknowledged; -ERR_IO data byte
 * not acknowledged, bus error or arbitration lost; -ERR_TIMEOUT a flag never came; -ERR_BUSY
 * bus busy before the START. After -ERR_IO (bus error, arbitration) and -ERR_TIMEOUT the
 * peripheral has been reset and reprogrammed; after -ERR_BUSY call i2c_config(). */

#endif /* CHIP_I2C_H */
