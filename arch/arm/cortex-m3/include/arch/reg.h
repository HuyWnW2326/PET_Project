/* arch/arm/cortex-m3/include/arch/reg.h */

#ifndef ARCH_REG_H
#define ARCH_REG_H

#include <stdint.h>

/* Every register access goes through these helpers; the width is part of the name. */

static inline uint32_t reg_read32(const volatile uint32_t *reg)
{
    return *reg;
}

static inline void reg_write32(volatile uint32_t *reg, uint32_t value)
{
    *reg = value;
}

/* Read-modify-write (this and the two below): never on registers with rc_w1 or write-only bits. */
static inline void reg_modify32(volatile uint32_t *reg, uint32_t mask, uint32_t value)
{
    uint32_t tmp = *reg;

    tmp &= ~mask;
    tmp |= (value & mask);
    *reg = tmp;
}

static inline void reg_set_bits32(volatile uint32_t *reg, uint32_t bits)
{
    *reg |= bits;
}

static inline void reg_clear_bits32(volatile uint32_t *reg, uint32_t bits)
{
    *reg &= ~bits;
}

static inline uint8_t reg_read8(const volatile uint8_t *reg)
{
    return *reg;
}

static inline void reg_write8(volatile uint8_t *reg, uint8_t value)
{
    *reg = value;
}

#endif /* ARCH_REG_H */
