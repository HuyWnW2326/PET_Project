/* chip/stm32f103/include/chip/flash.h */

#ifndef CHIP_FLASH_H
#define CHIP_FLASH_H

#include <stdbool.h>
#include <stdint.h>

#include "chip/flash_regs.h"

/* Read access (ACR). latency: FLASH_ACR_LATENCY_WS*. Raise the latency before raising SYSCLK,
 * lower it after lowering SYSCLK. */
void flash_set_latency(uint32_t latency);
uint32_t flash_get_latency(void);

/* Switch the prefetch buffer only while SYSCLK <= 24 MHz and HCLK = SYSCLK (PM0075 §2.2.1).
 * It is on after reset and must stay on while the AHB prescaler is not 1. */
void flash_enable_prefetch(void);
void flash_disable_prefetch(void);
bool flash_get_prefetch_status(void);

#endif /* CHIP_FLASH_H */
