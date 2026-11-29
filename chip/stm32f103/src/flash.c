/* chip/stm32f103/src/flash.c */

#include <stdbool.h>
#include <stdint.h>

#include "arch/reg.h"
#include "chip/flash.h"
#include "chip/hardware/flash_regs.h"
#include "lib/err.h"

/* Read access */

void flash_set_latency(uint32_t latency)
{
    BSP_ASSERT(latency <= FLASH_ACR_LATENCY_WS2); /* other values are reserved */

    reg_modify32(&FLASH->ACR, FLASH_ACR_LATENCY_MSK, latency << FLASH_ACR_LATENCY_POS);
}

uint32_t flash_get_latency(void)
{
    return (reg_read32(&FLASH->ACR) & FLASH_ACR_LATENCY_MSK) >> FLASH_ACR_LATENCY_POS;
}

void flash_enable_prefetch(void)
{
    reg_set_bits32(&FLASH->ACR, FLASH_ACR_PRFTBE_MSK);
}

void flash_disable_prefetch(void)
{
    reg_clear_bits32(&FLASH->ACR, FLASH_ACR_PRFTBE_MSK);
}

bool flash_get_prefetch_status(void)
{
    return (reg_read32(&FLASH->ACR) & FLASH_ACR_PRFTBS_MSK) != 0U;
}
