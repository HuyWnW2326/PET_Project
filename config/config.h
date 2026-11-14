/* config/config.h */

#ifndef PROJECT_CONFIG_H
#define PROJECT_CONFIG_H

/* Force-included into every source file by the Makefile (-include); never #include it. */

#define CONFIG_HSE_FREQ_HZ  8000000UL  /* 8 MHz crystal */
#define CONFIG_SYSCLK_HZ    72000000UL /* 72 MHz */
#define CONFIG_TICK_RATE_HZ 1000UL     /* 1 ms per tick */

#define CONFIG_ASSERT /* BSP_ASSERT checks on; remove for a release build */

#endif /* PROJECT_CONFIG_H */
