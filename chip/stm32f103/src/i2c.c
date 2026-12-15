/* chip/stm32f103/src/i2c.c */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/critical.h"
#include "arch/irq.h"
#include "arch/nvic.h"
#include "arch/reg.h"
#include "chip/afio.h"
#include "chip/clock.h"
#include "chip/dma.h"
#include "chip/gpio.h"
#include "chip/hardware/i2c_regs.h"
#include "chip/i2c.h"
#include "chip/irq.h"
#include "chip/pinmap.h"
#include "chip/rcc.h"
#include "lib/err.h"

#define I2C_NINST           2U
#define I2C_ADDR_MAX        0x7FU
#define I2C_STANDARD_MAX_HZ 88000UL   /* 88 kHz */
#define I2C_FAST_MIN_HZ     100000UL  /* 100 kHz, excluded */
#define I2C_FAST_MAX_HZ     400000UL  /* 400 kHz */
#define I2C_STANDARD_PCLK   2000000UL /* 2 MHz */
#define I2C_FAST_PCLK       4000000UL /* 4 MHz */
#define I2C_STANDARD_RISE   1000U     /* ns */
#define I2C_FAST_RISE       300U      /* ns */
#define I2C_CCR_MIN         4U
#define I2C_CCR_MIN_16_9    1U
#define I2C_WAIT_BYTES      10U
#define I2C_BYTE_BITS       9U       /* 8 data bits and the acknowledge */
#define I2C_CLEAR_PULSES    9U
#define I2C_CLEAR_HZ        100000UL /* 100 kHz */
#define I2C_SR1_ERR_MSK     (I2C_SR1_BERR_MSK | I2C_SR1_ARLO_MSK | I2C_SR1_AF_MSK)
#define I2C_DMA_NDT_MAX     0xFFFFUL

typedef enum
{
    I2C_PHASE_IDLE,
    I2C_PHASE_SB_W,   /* START sent, write address next */
    I2C_PHASE_ADDR_W, /* write address sent */
    I2C_PHASE_DATA_W, /* data bytes on BTF */
    I2C_PHASE_SB_R,   /* repeated START sent, read address next */
    I2C_PHASE_ADDR_R, /* read address sent */
    I2C_PHASE_RX1,    /* single byte on RxNE */
    I2C_PHASE_DMA_R   /* bytes by DMA */
} i2c_phase_t;

typedef struct
{
    volatile bool busy;
    volatile i2c_phase_t phase;
    uint32_t addr_byte;
    const uint8_t *wbuf;
    size_t wlen;
    size_t widx;
    uint8_t *rbuf;
    size_t rlen;
    i2c_cb_t cb;
    void *arg;
} i2c_xfer_t;

typedef struct
{
    bool configured;
    bool dmaen;
    uint32_t cr2;
    uint32_t ccr;
    uint32_t trise;
    uint32_t timeout;  /* loop bound */
    uint32_t half_bit; /* bus clear: delay loops for half an SCL period */
    i2c_xfer_t xfer;
} i2c_state_t;

static i2c_regs_t *const g_i2c_ports[I2C_NINST] = {I2C1, I2C2};
static const uint32_t g_i2c_rcc_ids[I2C_NINST]  = {RCC_I2C1, RCC_I2C2};
static const uint32_t g_i2c_scl_pins[I2C_NINST] = {GPIO_I2C1_SCL, GPIO_I2C2_SCL};
static const uint32_t g_i2c_sda_pins[I2C_NINST] = {GPIO_I2C1_SDA, GPIO_I2C2_SDA};
static const int g_i2c_ev_irqs[I2C_NINST]       = {IRQ_I2C1_EV, IRQ_I2C2_EV};
static const int g_i2c_er_irqs[I2C_NINST]       = {IRQ_I2C1_ER, IRQ_I2C2_ER};
static const dma_ch_t g_i2c_rx_chs[I2C_NINST]   = {DMA_CH_I2C1_RX, DMA_CH_I2C2_RX};

static i2c_state_t g_i2c_state[I2C_NINST];

static i2c_regs_t *i2c_get_regs(i2c_id_t id)
{
    BSP_ASSERT((uint32_t)id < I2C_NINST);
    return g_i2c_ports[id];
}

static void i2c_delay(uint32_t loops)
{
    for (volatile uint32_t i = 0U; i < loops; i++)
    {
    }
}

/* Bus clear: drive one line as an open-drain output and check that it reached the level. */
static bool i2c_drive(uint32_t pin, bool level, const i2c_state_t *state)
{
    gpio_write(pin, level);
    i2c_delay(state->half_bit);

    for (uint32_t i = 0; i < state->timeout; i++)
    {
        if (gpio_read(pin) == level)
        {
            return true;
        }
    }
    return false;
}

static int i2c_clear_bus(i2c_id_t id, const i2c_state_t *state)
{
    uint32_t od  = GPIO_CFG_CNF_OUTOD | GPIO_CFG_OUTPUT_SET;
    uint32_t scl = (g_i2c_scl_pins[id] & ~GPIO_CFG_CNF_MSK) | od;
    uint32_t sda = (g_i2c_sda_pins[id] & ~GPIO_CFG_CNF_MSK) | od;

    /* An open-drain output at 1 only releases the line: a slave can still hold it low. */
    gpio_config(scl);
    gpio_config(sda);
    if (!i2c_drive(scl, true, state))
    {
        return -ERR_BUSY;
    }

    /* A slave cut off in the middle of a byte holds SDA low until it has clocked the rest out. */
    for (uint32_t i = 0; (i < I2C_CLEAR_PULSES) && !gpio_read(sda); i++)
    {
        if (!i2c_drive(scl, false, state) || !i2c_drive(scl, true, state))
        {
            return -ERR_BUSY;
        }
    }

    /* START then STOP by hand: every slave goes idle, and both input filters see an edge, which
     * releases a BUSY flag stuck since power-on. */
    bool ok = i2c_drive(sda, false, state) && i2c_drive(scl, false, state) &&
              i2c_drive(scl, true, state) && i2c_drive(sda, true, state);

    return ok ? 0 : -ERR_BUSY;
}

/* SWRST clears every register, so the saved configuration is written again after it. */
static void i2c_init_regs(i2c_regs_t *regs, const i2c_state_t *state)
{
    reg_write32(&regs->CR1, I2C_CR1_SWRST_MSK);
    reg_write32(&regs->CR1, 0U);
    reg_write32(&regs->CR2, state->cr2);
    reg_write32(&regs->OAR1, I2C_OAR1_BIT14_MSK);
    reg_write32(&regs->CCR, state->ccr);
    reg_write32(&regs->TRISE, state->trise);
    reg_write32(&regs->CR1, I2C_CR1_PE_MSK);
}

static int i2c_wait_clear(const volatile uint32_t *reg, uint32_t mask, uint32_t timeout)
{
    for (uint32_t i = 0; i < timeout; i++)
    {
        if ((reg_read32(reg) & mask) == 0U)
        {
            return 0;
        }
    }
    return -ERR_TIMEOUT;
}

/* The STOP of the previous transfer may still be on its way. */
static int i2c_wait_idle(i2c_regs_t *regs, const i2c_state_t *state)
{
    if ((i2c_wait_clear(&regs->CR1, I2C_CR1_STOP_MSK, state->timeout) != 0) ||
        (i2c_wait_clear(&regs->SR2, I2C_SR2_BUSY_MSK, state->timeout) != 0))
    {
        return -ERR_BUSY;
    }
    return 0;
}

/* Wait for one of flags in SR1. An error flag ends the wait: AF gives -ERR_NODEV, which the
 * data phase turns into -ERR_IO; ARLO and BERR give -ERR_IO. */
static int i2c_wait_flag(i2c_regs_t *regs, const i2c_state_t *state, uint32_t flags)
{
    for (uint32_t i = 0; i < state->timeout; i++)
    {
        uint32_t sr1 = reg_read32(&regs->SR1);

        if ((sr1 & I2C_SR1_ERR_MSK) != 0U)
        {
            return ((sr1 & I2C_SR1_AF_MSK) != 0U) ? -ERR_NODEV : -ERR_IO;
        }
        if ((sr1 & flags) != 0U)
        {
            return 0;
        }
    }
    return -ERR_TIMEOUT;
}

/* Reading SR1 then SR2 clears ADDR and releases SCL. */
static void i2c_clear_addr(i2c_regs_t *regs)
{
    (void)reg_read32(&regs->SR1);
    (void)reg_read32(&regs->SR2);
}

/* START (or repeated START) and the address byte; returns with ADDR still set. */
static int i2c_start(i2c_regs_t *regs, const i2c_state_t *state, uint32_t addr_byte)
{
    reg_set_bits32(&regs->CR1, I2C_CR1_START_MSK);

    /* SB that never comes means the START was lost to a misplaced STOP on the bus. */
    int ret = i2c_wait_flag(regs, state, I2C_SR1_SB_MSK);

    if (ret != 0)
    {
        return ret;
    }

    /* The SR1 read of the wait and this DR write clear SB. */
    reg_write32(&regs->DR, addr_byte);
    return i2c_wait_flag(regs, state, I2C_SR1_ADDR_MSK);
}

/* After ADDR is cleared: first byte on TxE, the next ones on BTF, so a late poll only stretches
 * SCL; ends with BTF set, ready for STOP or a repeated START. */
static int i2c_send(i2c_regs_t *regs, const i2c_state_t *state, const uint8_t *bytes, size_t len)
{
    for (size_t i = 0; i < len; i++)
    {
        int ret = i2c_wait_flag(regs, state, (i == 0U) ? I2C_SR1_TXE_MSK : I2C_SR1_BTF_MSK);

        if (ret != 0)
        {
            return (ret == -ERR_NODEV) ? -ERR_IO : ret;
        }
        reg_write32(&regs->DR, bytes[i]);
    }

    if (len == 0U)
    {
        return 0;
    }

    int ret = i2c_wait_flag(regs, state, I2C_SR1_BTF_MSK);

    return (ret == -ERR_NODEV) ? -ERR_IO : ret;
}

/* Master receiver, reading on BTF: the critical sections hold the steps the hardware needs done
 * before the current byte ends, and they contain no wait. Returns with STOP requested. */
static int i2c_receive(i2c_regs_t *regs, const i2c_state_t *state, uint32_t addr_byte,
                       uint8_t *bytes, size_t len)
{
    uint32_t cr1 = 0U;
    uint32_t primask;
    int ret;

    if (len == 2U)
    {
        cr1 = I2C_CR1_POS_MSK | I2C_CR1_ACK_MSK;
    }
    else if (len > 2U)
    {
        cr1 = I2C_CR1_ACK_MSK;
    }
    reg_modify32(&regs->CR1, I2C_CR1_POS_MSK | I2C_CR1_ACK_MSK, cr1);

    ret = i2c_start(regs, state, addr_byte);
    if (ret != 0)
    {
        return ret;
    }

    if (len == 1U)
    {
        /* ACK is already 0: the only byte gets a NACK. */
        primask = critical_enter();
        i2c_clear_addr(regs);
        reg_set_bits32(&regs->CR1, I2C_CR1_STOP_MSK);
        critical_exit(primask);

        ret = i2c_wait_flag(regs, state, I2C_SR1_RXNE_MSK);
        if (ret != 0)
        {
            return ret;
        }
        bytes[0] = (uint8_t)reg_read32(&regs->DR);
        return 0;
    }

    if (len == 2U)
    {
        /* With POS, clearing ACK here NACKs the second byte. */
        primask = critical_enter();
        i2c_clear_addr(regs);
        reg_clear_bits32(&regs->CR1, I2C_CR1_ACK_MSK);
        critical_exit(primask);

        ret = i2c_wait_flag(regs, state, I2C_SR1_BTF_MSK);
        if (ret != 0)
        {
            return ret;
        }

        /* Byte 1 must be read before the STOP leaves, or byte 2 is shifted by one bit. */
        primask = critical_enter();
        reg_set_bits32(&regs->CR1, I2C_CR1_STOP_MSK);
        bytes[0] = (uint8_t)reg_read32(&regs->DR);
        critical_exit(primask);
        bytes[1] = (uint8_t)reg_read32(&regs->DR);
        return 0;
    }

    i2c_clear_addr(regs);

    /* On BTF byte i is in DR and byte i + 1 in the shift register. */
    size_t i = 0;

    for (; (len - i) > 3U; i++)
    {
        ret = i2c_wait_flag(regs, state, I2C_SR1_BTF_MSK);
        if (ret != 0)
        {
            return ret;
        }
        bytes[i] = (uint8_t)reg_read32(&regs->DR);
    }

    ret = i2c_wait_flag(regs, state, I2C_SR1_BTF_MSK);
    if (ret != 0)
    {
        return ret;
    }

    /* Reading byte N-2 starts byte N, which gets the NACK; byte N-1 must be read before the STOP
     * leaves, or byte N is shifted by one bit. */
    reg_clear_bits32(&regs->CR1, I2C_CR1_ACK_MSK);
    primask  = critical_enter();
    bytes[i] = (uint8_t)reg_read32(&regs->DR);
    reg_set_bits32(&regs->CR1, I2C_CR1_STOP_MSK);
    bytes[i + 1U] = (uint8_t)reg_read32(&regs->DR);
    critical_exit(primask);

    ret = i2c_wait_flag(regs, state, I2C_SR1_RXNE_MSK);
    if (ret != 0)
    {
        return ret;
    }
    bytes[i + 2U] = (uint8_t)reg_read32(&regs->DR);
    return 0;
}

/* End of a transfer: wait for the STOP to leave (no CR1 write is allowed before), or recover. */
static int i2c_end(i2c_regs_t *regs, const i2c_state_t *state, int ret)
{
    if ((ret != 0) && ((reg_read32(&regs->SR1) & I2C_SR1_AF_MSK) != 0U))
    {
        /* SR1 error flags are rc_w0: writing the complement clears AF alone. */
        reg_write32(&regs->SR1, ~I2C_SR1_AF_MSK);
        reg_set_bits32(&regs->CR1, I2C_CR1_STOP_MSK);
    }
    else if (ret != 0)
    {
        /* Bus error, arbitration lost or a lost flag: the state machine is unknown. */
        i2c_init_regs(regs, state);
        return ret;
    }

    if (i2c_wait_clear(&regs->CR1, I2C_CR1_STOP_MSK, state->timeout) != 0)
    {
        i2c_init_regs(regs, state);
        return -ERR_TIMEOUT;
    }
    reg_clear_bits32(&regs->CR1, I2C_CR1_POS_MSK | I2C_CR1_ACK_MSK);
    return ret;
}

/* One CR1 write: no CR1 write is allowed after it until the hardware clears STOP. */
static void i2c_set_stop(i2c_regs_t *regs)
{
    reg_modify32(&regs->CR1, I2C_CR1_ACK_MSK | I2C_CR1_POS_MSK | I2C_CR1_STOP_MSK,
                 I2C_CR1_STOP_MSK);
}

static void i2c_finish(i2c_id_t id, int ret)
{
    i2c_state_t *state = &g_i2c_state[id];
    i2c_xfer_t *xfer   = &state->xfer;
    i2c_cb_t cb        = xfer->cb;
    void *arg          = xfer->arg;

    reg_write32(&g_i2c_ports[id]->CR2, state->cr2);
    if (state->dmaen)
    {
        dma_stop(g_i2c_rx_chs[id]);
    }
    xfer->phase = I2C_PHASE_IDLE;
    xfer->busy  = false;
    cb(id, ret, arg);
}

static int i2c_ev_isr(int irq, void *arg)
{
    i2c_id_t id        = (i2c_id_t)(uintptr_t)arg;
    i2c_regs_t *regs   = g_i2c_ports[id];
    i2c_state_t *state = &g_i2c_state[id];
    i2c_xfer_t *xfer   = &state->xfer;
    uint32_t sr1       = reg_read32(&regs->SR1);
    uint32_t primask;

    (void)irq;

    /* A flag that is not the awaited one (BTF until a repeated START leaves) is left alone. */
    switch (xfer->phase)
    {
    case I2C_PHASE_SB_W:
    case I2C_PHASE_SB_R:
        if ((sr1 & I2C_SR1_SB_MSK) != 0U)
        {
            bool rd = xfer->phase == I2C_PHASE_SB_R;

            /* The SR1 read above and this DR write clear SB. */
            reg_write32(&regs->DR, xfer->addr_byte | (rd ? 1U : 0U));
            xfer->phase = rd ? I2C_PHASE_ADDR_R : I2C_PHASE_ADDR_W;
        }
        break;

    case I2C_PHASE_ADDR_W:
        if ((sr1 & I2C_SR1_ADDR_MSK) != 0U)
        {
            (void)reg_read32(&regs->SR2);
            if (xfer->wlen == 0U)
            {
                i2c_set_stop(regs);
                i2c_finish(id, 0);
            }
            else
            {
                reg_write32(&regs->DR, xfer->wbuf[0]);
                xfer->widx  = 1U;
                xfer->phase = I2C_PHASE_DATA_W;
            }
        }
        break;

    case I2C_PHASE_DATA_W:
        if ((sr1 & I2C_SR1_BTF_MSK) != 0U)
        {
            if (xfer->widx < xfer->wlen)
            {
                reg_write32(&regs->DR, xfer->wbuf[xfer->widx]);
                xfer->widx++;
            }
            else if (xfer->rlen != 0U)
            {
                reg_set_bits32(&regs->CR1, I2C_CR1_START_MSK);
                xfer->phase = I2C_PHASE_SB_R;
            }
            else
            {
                i2c_set_stop(regs);
                i2c_finish(id, 0);
            }
        }
        break;

    case I2C_PHASE_ADDR_R:
        if ((sr1 & I2C_SR1_ADDR_MSK) == 0U)
        {
            break;
        }
        if (xfer->rlen == 1U)
        {
            /* ACK is already 0: the only byte gets a NACK. */
            primask = critical_enter();
            (void)reg_read32(&regs->SR2);
            i2c_set_stop(regs);
            critical_exit(primask);
            xfer->phase = I2C_PHASE_RX1;
            reg_set_bits32(&regs->CR2, I2C_CR2_ITBUFEN_MSK);
        }
        else
        {
            /* DMAEN before ADDR is cleared; the event interrupt stays off until the end. */
            xfer->phase = I2C_PHASE_DMA_R;
            reg_write32(&regs->CR2,
                        state->cr2 | I2C_CR2_ITERREN_MSK | I2C_CR2_DMAEN_MSK | I2C_CR2_LAST_MSK);
            (void)reg_read32(&regs->SR2);
        }
        break;

    case I2C_PHASE_RX1:
        if ((sr1 & I2C_SR1_RXNE_MSK) != 0U)
        {
            xfer->rbuf[0] = (uint8_t)reg_read32(&regs->DR);
            i2c_finish(id, 0);
        }
        break;

    default:
        break;
    }
    return 0;
}

static int i2c_er_isr(int irq, void *arg)
{
    i2c_id_t id        = (i2c_id_t)(uintptr_t)arg;
    i2c_regs_t *regs   = g_i2c_ports[id];
    i2c_state_t *state = &g_i2c_state[id];
    i2c_phase_t phase  = state->xfer.phase;
    uint32_t sr1       = reg_read32(&regs->SR1);

    (void)irq;

    if (phase == I2C_PHASE_IDLE)
    {
        /* Error flags are rc_w0: writing 0 clears them all. */
        reg_write32(&regs->SR1, 0U);
        return 0;
    }

    if ((sr1 & (I2C_SR1_ERR_MSK & ~I2C_SR1_AF_MSK)) == 0U)
    {
        bool addr = (phase == I2C_PHASE_ADDR_W) || (phase == I2C_PHASE_ADDR_R);

        reg_write32(&regs->SR1, ~I2C_SR1_AF_MSK);
        i2c_set_stop(regs);
        i2c_finish(id, addr ? -ERR_NODEV : -ERR_IO);
        return 0;
    }

    /* Bus error, arbitration lost or any other flag: the state machine is unknown. */
    i2c_init_regs(regs, state);
    i2c_finish(id, -ERR_IO);
    return 0;
}

static void i2c_dma_rx_isr(dma_ch_t ch, dma_evt_t evt, void *arg)
{
    i2c_id_t id        = (i2c_id_t)(uintptr_t)arg;
    i2c_regs_t *regs   = g_i2c_ports[id];
    i2c_state_t *state = &g_i2c_state[id];

    (void)ch;

    if (state->xfer.phase != I2C_PHASE_DMA_R)
    {
        return;
    }

    /* LAST has already NACKed the last byte. */
    if (evt == DMA_EVT_TC)
    {
        i2c_set_stop(regs);
        i2c_finish(id, 0);
        return;
    }
    i2c_init_regs(regs, state);
    i2c_finish(id, -ERR_IO);
}

static void i2c_config_dma(i2c_id_t id, bool dmaen)
{
    i2c_state_t *state = &g_i2c_state[id];
    dma_ch_t ch        = g_i2c_rx_chs[id];

    if (!dmaen)
    {
        if (state->dmaen)
        {
            dma_deinit(ch);
        }
        return;
    }

    /* 16-bit reads of DR: the I2C registers take 16- or 32-bit accesses. */
    const dma_cfg_t cfg = {.dir   = DMA_CCR_DIR_FROM_PERIPH,
                           .psize = DMA_CCR_PSIZE_16BIT,
                           .msize = DMA_CCR_MSIZE_8BIT,
                           .pl    = DMA_CCR_PL_VERY_HIGH,
                           .minc  = true};

    dma_config(ch, &cfg);
    if (!state->dmaen)
    {
        int ret = dma_attach(ch, DMA_EVT_TC, i2c_dma_rx_isr, (void *)(uintptr_t)id);

        BSP_ASSERT(ret == 0);
        ret = dma_attach(ch, DMA_EVT_TE, i2c_dma_rx_isr, (void *)(uintptr_t)id);
        BSP_ASSERT(ret == 0);
        (void)ret;
    }
}

int i2c_config(i2c_id_t id, const i2c_cfg_t *cfg)
{
    i2c_regs_t *regs   = i2c_get_regs(id);
    i2c_state_t *state = &g_i2c_state[id];

    BSP_ASSERT(cfg != NULL);
    BSP_ASSERT(cfg->speed != 0U);
    BSP_ASSERT(cfg->duty <= I2C_CCR_DUTY_16_9);
    BSP_ASSERT(!state->xfer.busy);
    /* PB5 carries the I2C1 SMBA signal whenever I2C1 is clocked. */
    BSP_ASSERT((id != I2C_ID_1) || ((AFIO_SPI1_REMAP == 0) && (AFIO_TIM3_REMAP != 2)));

    bool fast     = cfg->speed > I2C_STANDARD_MAX_HZ;
    uint32_t pclk = clock_get_pclk1();

    if ((fast && ((cfg->speed <= I2C_FAST_MIN_HZ) || (cfg->speed > I2C_FAST_MAX_HZ))) ||
        (pclk < (fast ? I2C_FAST_PCLK : I2C_STANDARD_PCLK)))
    {
        return -ERR_INVAL;
    }

    bool duty_16_9 = fast && (cfg->duty == I2C_CCR_DUTY_16_9);
    uint32_t div   = fast ? (duty_16_9 ? 25U : 3U) : 2U; /* SCL period in units of CCR */
    uint32_t ccr   = (pclk + (div * cfg->speed) - 1U) / (div * cfg->speed);
    uint32_t mhz   = pclk / 1000000UL;

    if ((ccr < (duty_16_9 ? I2C_CCR_MIN_16_9 : I2C_CCR_MIN)) || (ccr > I2C_CCR_CCR_MSK))
    {
        return -ERR_INVAL;
    }

    uint32_t fs   = fast ? I2C_CCR_FS_FAST : I2C_CCR_FS_STANDARD;
    uint32_t duty = duty_16_9 ? I2C_CCR_DUTY_16_9 : I2C_CCR_DUTY_2;

    state->cr2   = mhz << I2C_CR2_FREQ_POS;
    state->ccr   = (ccr << I2C_CCR_CCR_POS) | (fs << I2C_CCR_FS_POS) | (duty << I2C_CCR_DUTY_POS);
    state->trise = ((mhz * (fast ? I2C_FAST_RISE : I2C_STANDARD_RISE)) / 1000U) + 1U;
    /* Each loop iteration takes at least one HCLK cycle, so the bounds cover the times. */
    state->timeout  = I2C_WAIT_BYTES * I2C_BYTE_BITS * (clock_get_hclk() / cfg->speed);
    state->half_bit = clock_get_hclk() / (2U * I2C_CLEAR_HZ);

    rcc_enable(g_i2c_rcc_ids[id]);
    reg_write32(&regs->CR1, 0U);

    i2c_config_dma(id, cfg->dmaen);
    state->dmaen = cfg->dmaen;

    if (!state->configured)
    {
        int ret = irq_attach(g_i2c_ev_irqs[id], i2c_ev_isr, (void *)(uintptr_t)id);

        BSP_ASSERT(ret == 0);
        ret = irq_attach(g_i2c_er_irqs[id], i2c_er_isr, (void *)(uintptr_t)id);
        BSP_ASSERT(ret == 0);
        (void)ret;
        nvic_enable_irq(g_i2c_ev_irqs[id]);
        nvic_enable_irq(g_i2c_er_irqs[id]);
        state->configured = true;
    }

    int ret = i2c_clear_bus(id, state);

    gpio_config(g_i2c_scl_pins[id]);
    gpio_config(g_i2c_sda_pins[id]);
    i2c_init_regs(regs, state);

    if ((ret == 0) && (i2c_wait_clear(&regs->SR2, I2C_SR2_BUSY_MSK, state->timeout) != 0))
    {
        ret = -ERR_BUSY;
    }
    return ret;
}

void i2c_deinit(i2c_id_t id)
{
    i2c_regs_t *regs   = i2c_get_regs(id);
    i2c_state_t *state = &g_i2c_state[id];

    if (!state->configured)
    {
        return;
    }

    i2c_stop(id);
    nvic_disable_irq(g_i2c_ev_irqs[id]);
    nvic_disable_irq(g_i2c_er_irqs[id]);
    irq_detach(g_i2c_ev_irqs[id]);
    irq_detach(g_i2c_er_irqs[id]);
    if (state->dmaen)
    {
        dma_deinit(g_i2c_rx_chs[id]);
        state->dmaen = false;
    }

    reg_write32(&regs->CR1, 0U);
    gpio_deinit(g_i2c_scl_pins[id]);
    gpio_deinit(g_i2c_sda_pins[id]);

    int ret = rcc_reset(g_i2c_rcc_ids[id]);

    BSP_ASSERT(ret == 0);
    (void)ret;
    rcc_disable(g_i2c_rcc_ids[id]);

    state->timeout    = 0U;
    state->configured = false;
}

int i2c_write(i2c_id_t id, uint8_t addr, const void *buf, size_t len)
{
    i2c_regs_t *regs   = i2c_get_regs(id);
    i2c_state_t *state = &g_i2c_state[id];

    BSP_ASSERT(state->timeout != 0U);
    BSP_ASSERT(addr <= I2C_ADDR_MAX);
    BSP_ASSERT((buf != NULL) || (len == 0U));
    BSP_ASSERT(!state->xfer.busy);

    if (i2c_wait_idle(regs, state) != 0)
    {
        return -ERR_BUSY;
    }

    int ret = i2c_start(regs, state, (uint32_t)addr << 1);

    if (ret == 0)
    {
        i2c_clear_addr(regs);
        ret = i2c_send(regs, state, buf, len);
    }
    if (ret == 0)
    {
        reg_set_bits32(&regs->CR1, I2C_CR1_STOP_MSK);
    }
    return i2c_end(regs, state, ret);
}

int i2c_read(i2c_id_t id, uint8_t addr, const void *wbuf, size_t wlen, void *rbuf, size_t rlen)
{
    i2c_regs_t *regs   = i2c_get_regs(id);
    i2c_state_t *state = &g_i2c_state[id];
    int ret            = 0;

    BSP_ASSERT(state->timeout != 0U);
    BSP_ASSERT(addr <= I2C_ADDR_MAX);
    BSP_ASSERT((wbuf != NULL) || (wlen == 0U));
    BSP_ASSERT((rbuf != NULL) && (rlen != 0U));
    BSP_ASSERT(!state->xfer.busy);

    if (i2c_wait_idle(regs, state) != 0)
    {
        return -ERR_BUSY;
    }

    if (wlen != 0U)
    {
        ret = i2c_start(regs, state, (uint32_t)addr << 1);
        if (ret == 0)
        {
            i2c_clear_addr(regs);
            ret = i2c_send(regs, state, wbuf, wlen);
        }
    }
    if (ret == 0)
    {
        ret = i2c_receive(regs, state, ((uint32_t)addr << 1) | 1U, rbuf, rlen);
    }
    return i2c_end(regs, state, ret);
}

static int i2c_xfer_start(i2c_id_t id, uint8_t addr, const void *wbuf, size_t wlen, void *rbuf,
                          size_t rlen, i2c_cb_t cb, void *arg)
{
    i2c_regs_t *regs   = i2c_get_regs(id);
    i2c_state_t *state = &g_i2c_state[id];
    i2c_xfer_t *xfer   = &state->xfer;

    BSP_ASSERT(state->configured);
    BSP_ASSERT(addr <= I2C_ADDR_MAX);
    BSP_ASSERT(cb != NULL);

    uint32_t primask = critical_enter();
    bool busy        = xfer->busy;

    xfer->busy = true;
    critical_exit(primask);

    if (busy)
    {
        return -ERR_BUSY;
    }
    if (i2c_wait_idle(regs, state) != 0)
    {
        xfer->busy = false;
        return -ERR_BUSY;
    }

    xfer->addr_byte = (uint32_t)addr << 1;
    xfer->wbuf      = wbuf;
    xfer->wlen      = wlen;
    xfer->widx      = 0U;
    xfer->rbuf      = rbuf;
    xfer->rlen      = rlen;
    xfer->cb        = cb;
    xfer->arg       = arg;
    xfer->phase     = ((wlen != 0U) || (rlen == 0U)) ? I2C_PHASE_SB_W : I2C_PHASE_SB_R;

    /* The channel waits for DMAEN, set on ADDR. */
    if (rlen >= 2U)
    {
        dma_start(g_i2c_rx_chs[id], (uintptr_t)&regs->DR, (uintptr_t)rbuf, (uint32_t)rlen);
    }
    reg_modify32(&regs->CR1, I2C_CR1_POS_MSK | I2C_CR1_ACK_MSK,
                 (rlen >= 2U) ? I2C_CR1_ACK_MSK : 0U);
    reg_write32(&regs->CR2, state->cr2 | I2C_CR2_ITEVTEN_MSK | I2C_CR2_ITERREN_MSK);
    reg_set_bits32(&regs->CR1, I2C_CR1_START_MSK);
    return 0;
}

int i2c_write_start(i2c_id_t id, uint8_t addr, const void *buf, size_t len, i2c_cb_t cb, void *arg)
{
    BSP_ASSERT((buf != NULL) || (len == 0U));
    return i2c_xfer_start(id, addr, buf, len, NULL, 0U, cb, arg);
}

int i2c_read_start(i2c_id_t id, uint8_t addr, const void *wbuf, size_t wlen, void *rbuf,
                   size_t rlen, i2c_cb_t cb, void *arg)
{
    BSP_ASSERT((uint32_t)id < I2C_NINST);
    BSP_ASSERT((wbuf != NULL) || (wlen == 0U));
    BSP_ASSERT((rbuf != NULL) && (rlen != 0U) && (rlen <= I2C_DMA_NDT_MAX));
    BSP_ASSERT((rlen == 1U) || g_i2c_state[id].dmaen);
    return i2c_xfer_start(id, addr, wbuf, wlen, rbuf, rlen, cb, arg);
}

void i2c_stop(i2c_id_t id)
{
    i2c_regs_t *regs   = i2c_get_regs(id);
    i2c_state_t *state = &g_i2c_state[id];

    /* Masked, so no vector of this instance runs halfway through. */
    uint32_t primask = critical_enter();

    if (state->xfer.busy)
    {
        if (state->dmaen)
        {
            dma_stop(g_i2c_rx_chs[id]);
        }
        i2c_init_regs(regs, state);
        state->xfer.phase = I2C_PHASE_IDLE;
        state->xfer.busy  = false;
    }
    critical_exit(primask);
}
