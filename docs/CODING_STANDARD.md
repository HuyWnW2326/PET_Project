# CODING_STANDARD.md — STM32F103C8T6 BSP

This document is the single source of truth for **how code is written** (naming, register access,
types, errors, formatting). **Where code goes** (layers, directories, boot, interrupt flow) is in
`docs/ARCHITECTURE.md`. **What is done and what is next** is in `docs/ROADMAP.md`.

When a situation has no rule yet: decide, then **write it here before writing code**.
Every item in this document is FINAL. To change a rule: edit this document first, then change the code.

---

## 1. Ground rules

- No ST CMSIS/HAL/LL (reading them for cross-checking is fine, copying is not).
- Sources of truth: RM0008 (peripherals), PM0056 (Cortex-M3 core), DS5319 (pinout), ES096 (errata).
- No IDE, no CMake. One `Makefile`.
- **(FINAL)** Target is the **STM32F103C8T6 only** (medium density, LQFP48, DS5319). Peripherals, registers, fields and bits that RM0008 lists but this part does not have (e.g. GPIOE–G, TIM5–8, UART4/5, DAC, SDIO, FSMC, DMA2) are left out.
- **(FINAL)** Out of project scope even though the C8T6 has them. Not written, no field macros, no API:
  - Low-power modes (Sleep/Stop/Standby) and the PWR peripheral, including Sleep-mode clock gating (`RCC_AHBENR` SRAMEN/FLITFEN) and `SCB_SCR` (SLEEPDEEP, SLEEPONEXIT, SEVONPEND).
  - Backup domain: LSE (32.768 kHz crystal), RTC, BKP registers, `RCC_BDCR`.
  - Clock security system (CSS) and RCC interrupts (`RCC_CIR`).
  - Reset-cause flags and LSI control (`RCC_CSR`); LSI is still started by hardware when the IWDG runs.
  - Clock output MCO (PA8).
  - Flash: half-cycle access (`FLASH_ACR` HLFCYA, low power), mass erase (`FLASH_CR` MER: code running from Flash would erase itself), Flash interrupts (`FLASH_CR` EOPIE/ERRIE: single bank, the CPU stalls during program/erase anyway), and any write to the option bytes (`FLASH_OPTKEYR`, `FLASH_CR` OPTPG/OPTER/OPTWRE). The option bytes are read only, through `FLASH_OBR`/`FLASH_WRPR`; their low-power bits nRST_STOP/nRST_STDBY have no macros.

  A register that is out of scope but sits between in-scope registers stays in the `<peri>_regs_t` struct, so the offsets stay right.

### 1.1 Definition of Done for one peripheral
A peripheral is marked done only when **all** of the following hold:
1. `<peri>_regs.h` contains **every** register in the Register map section of RM0008 that exists on the STM32F103C8T6, each offset checked by hand. Field macros are written for every in-scope register.
2. Every field has `_POS` and `_MSK`; multi-valued fields have value macros.
3. The driver covers **every in-scope feature** of the peripheral (not only what the vehicle needs).
4. The build is clean with `-Wall -Wextra -Werror`.
5. It has been exercised on the real board (status `HW` in `docs/ROADMAP.md`).

---

## 2. Naming

### 2.1 General
- ASCII only. `snake_case` for files, functions, variables and types; `UPPER_SNAKE` for macros and constants.
- No invented abbreviations. Abbreviate only as RM0008 does (`rcc`, `gpio`, `CRL`, `IDR`, ...).
- No name starting with `_` followed by an uppercase letter, and no name containing `__` (reserved for the compiler / C standard).
- **Exception (FINAL):** handler names of system exceptions and the vector table follow the ARM/CMSIS style: `Reset_Handler`, `Default_Handler`, `NMI_Handler`, `HardFault_Handler`, `MemManage_Handler`, `BusFault_Handler`, `UsageFault_Handler`, `SVC_Handler`, `DebugMon_Handler`, `PendSV_Handler`, `SysTick_Handler`. This applies to these names only; every other function is `snake_case`.
- Linker-script symbols (`_estack`, `_sidata`, `_sdata`, `_edata`, `_sbss`, `_ebss`) start with `_` plus a lowercase letter and are allowed.
- **(FINAL)** Variables with file scope (`static`) or global scope start with `g_` (`g_irq_table`, `g_systick_ticks`). Local variables and parameters have no prefix.
- **(FINAL)** The prefix `CONFIG_` is reserved for configuration macros in `config/config.h` (see 2.7). Nothing else may use it.

### 2.2 Files
| Kind | Pattern | Example |
|---|---|---|
| Registers (one block per file) | `<peri>_regs.h` | `gpio_regs.h`, `scb_regs.h` |
| Driver API | `<peri>.h` / `<peri>.c` | `gpio.h`, `gpio.c` |

### 2.3 Functions — `<peri>_<func>`
- The prefix is the lowercase peripheral name: `gpio_`, `rcc_`, `usart_`, `nvic_`, `systick_`.
- Use the standard verbs below, **no other synonyms**:

| Verb | Meaning |
|---|---|
| `init` / `deinit` | Bring to a usable state / back to default |
| `config` | Apply one configuration |
| `enable` / `disable` | Turn a block or feature on/off |
| `get_<x>` / `set_<x>` | Read/write one property |
| `read` / `write` | Read/write data |
| `clear_<x>` | Clear a flag/state |
| `reset` | Reset a peripheral or the system to its reset state (e.g. `rcc_reset(id)`) |
| `wait_<x>` | Poll a hardware flag with a timeout; `static` helpers only, returns `0` or `-ERR_TIMEOUT` |
| `attach` / `detach` | Register / unregister an interrupt handler: `irq_attach()` / `irq_detach()` only (see ARCHITECTURE.md) |

Examples: `rcc_enable(id)`, `gpio_config(cfgset)`, `gpio_write(cfgset, level)`, `irq_attach(irq, handler, arg)`.
- File-internal functions are `static`, **not** declared in a header, and named `<peri>_<func>` as usual (no special prefix, since they are `static`).
- With several instances (GPIOA/B/C, USART1/2/3, ...): the first parameter is the instance pointer/ID.
- **(FINAL)** A parameter that carries the value of one register field is named after that field in lowercase and takes the field's value macros: `rcc_set_ppre1(uint32_t ppre1)` is called as `rcc_set_ppre1(RCC_CFGR_PPRE1_DIV2)`. No parallel enum is defined for such a field.
- **(FINAL)** Interrupt numbers are passed as `int irq` in the arch API (`irq_*`, `nvic_*`), not as `irq_num_t`: arch must not depend on the chip's enum, and handlers receive `int irq`. Callers pass `IRQ_<NAME>` values.

### 2.4 Types
- Register map: `<peri>_regs_t` (e.g. `gpio_regs_t`).
- Configuration: `<peri>_cfg_t`.
- Enum: type `<peri>_<name>_t`, values `<PERI>_<NAME>_<VALUE>`.
- **Exception (FINAL):** the interrupt number enum `irq_num_t` has values named `IRQ_<NAME>` after RM0008 (e.g. `IRQ_WWDG`, `IRQ_USART1`), not `IRQ_NUM_<NAME>`.
- Callback: `<peri>_cb_t`.

### 2.5 Register macros
- Instance base address: `<INST>_BASE`; instance pointer: `<INST>`.
- **(FINAL)** Chip base addresses live in `"chip/memmap.h"` only, written as **absolute values** (no bus base + offset) so each line matches RM0008 §3.3 "Register boundary addresses" 1-to-1. The same file holds the non-peripheral addresses (Flash, SRAM, bit-band, unique ID, flash size). `<peri>_regs.h` includes it and defines the instance pointer next to the struct:
  ```c
  /* chip/memmap.h */
  #define GPIOA_BASE  0x40010800UL

  /* chip/gpio_regs.h */
  #define GPIOA       ((gpio_regs_t *)GPIOA_BASE)
  ```
- Core registers (SCB, NVIC, SysTick) are fixed by ARM (PM0056) and identical on every Cortex-M3; their `_BASE` is defined in their own `arch/<blk>_regs.h`, since arch may not include `chip/memmap.h`.
- Field: `<PERI>_<REG>_<FIELD>_POS` and `<PERI>_<REG>_<FIELD>_MSK`
  ```c
  #define RCC_CR_HSEON_POS   16U
  #define RCC_CR_HSEON_MSK   (1UL << RCC_CR_HSEON_POS)
  ```
- Multi-bit field value: `<PERI>_<REG>_<FIELD>_<VALUE>`
  ```c
  #define RCC_CFGR_SW_HSE    1UL
  #define RCC_CFGR_SW_PLL    2UL
  ```
- **Use the exact register and field names of RM0008** so lookups are 1-to-1 (do not invent names).
- Fields repeated by index (CNF0..CNF7, MODE0..MODE7): keep the index in the name.

### 2.6 Register structs (FINAL)
- Registers are accessed **through structs**, not individual defines.
- Members are **uppercase**, exactly as in RM0008 (like CMSIS): `GPIOA->CRL`, `GPIOA->BSRR`.
- Gaps: `RESERVED<N>` (numbered upward).
- Register members are `volatile uint32_t`. Exception: `volatile uint16_t` or `volatile uint8_t` only when the manual specifies access of that width (e.g. `NVIC->IPR`, `SCB->SHPR` are byte-accessed).
- `RESERVED<N>` members are gaps that nothing reads or writes, so they are **not** `volatile` (`uint32_t RESERVED<N>[...]`).
- **(FINAL)** No `_Static_assert` for checking offsets; offsets are checked by hand against the Register map table (see 1.1).
- No macro may share a name with a member (for example no macro named `CRL` or `ODR`).

### 2.7 Configuration (FINAL)
- All configuration lives in `config/config.h`, and every macro there starts with `CONFIG_`.
- `config.h` is **force-included** into every source file by the Makefile (`-include config/config.h`). No file `#include`s it. Reason: a file that forgot the include would silently see every `#ifdef CONFIG_X` as false.
- Peripheral enable switches: `CONFIG_STM32_<PERI>`, e.g. `CONFIG_STM32_USART1`, `CONFIG_STM32_TIM2`.
- Values: `CONFIG_HSE_FREQ_HZ`, `CONFIG_SYSCLK_HZ`, `CONFIG_TICK_RATE_HZ`. Switches: `CONFIG_ASSERT`.
- `arch/` does not read configuration values (frequencies, rates); it receives them as function parameters (e.g. `systick_init(cpu_hz, tick_hz)`).

### 2.8 Includes and include guards (FINAL)
- Project headers are included **with their namespace** and in quotes: `#include "arch/nvic.h"`, `#include "chip/irq.h"`, `#include "lib/err.h"`. Standard headers use angle brackets: `#include <stdint.h>`.
- Order: standard headers, one blank line, project headers. Each group is sorted alphabetically.
- The guard is the namespaced include path in uppercase, with `/` and `.` replaced by `_`: `"arch/nvic.h"` → `ARCH_NVIC_H`, `"chip/gpio_regs.h"` → `CHIP_GPIO_REGS_H`, `"lib/err.h"` → `LIB_ERR_H`.
- Exception: `config/config.h` uses `PROJECT_CONFIG_H`, because `CONFIG_` is reserved (2.1).
- Use `#ifndef` / `#define` / `#endif`, not `#pragma once`. The closing `#endif` carries a comment with the guard name, e.g. `#endif /* ARCH_NVIC_H */`.

---

## 3. Register access

1. Access registers only through structs (`GPIOA->CRL`); no raw addresses scattered around.
2. Read, write and read-modify-write go through the helpers in `"arch/reg.h"`. The access width is part of the name:
   ```c
   static inline uint32_t reg_read32(const volatile uint32_t *reg);
   static inline void reg_write32(volatile uint32_t *reg, uint32_t value);
   static inline void reg_modify32(volatile uint32_t *reg, uint32_t mask, uint32_t value);
   static inline void reg_set_bits32(volatile uint32_t *reg, uint32_t bits);
   static inline void reg_clear_bits32(volatile uint32_t *reg, uint32_t bits);
   static inline uint8_t reg_read8(const volatile uint8_t *reg);
   static inline void reg_write8(volatile uint8_t *reg, uint8_t value);
   ```
   Byte-accessed registers (`NVIC->IPR`, `SCB->SHPR`) use `reg_read8` / `reg_write8`. There are no 16-bit helpers yet: add `reg_read16` / `reg_write16` here before a peripheral needs them.
3. Atomic set/reset registers (ISER, ICER, ISPR, ICPR, BSRR, BRR): write with `reg_write32`, no read-modify-write (`reg_modify32`).
4. Flags cleared by writing 0 or 1 (rc_w0, rc_w1): note the access type right next to the definition.
5. After enabling a peripheral clock (RCC_xxxENR), read the ENR register back before touching the peripheral. ES096 lists no such erratum for the F103 (it exists for F2/F4); the read-back is a cheap guard against bus write buffering.

---

## 4. Data types and C

- Standard: `-std=gnu11`. Use `<stdint.h>`, `<stdbool.h>`, `<stddef.h>`.
- No `int/long/short` for hardware data; use `uint8_t/16_t/32_t`.
- **(FINAL)** A function whose result is yes/no returns `bool` (`nvic_get_pending()`, `systick_get_flag()`). `int` return values are reserved for error codes (section 5).
- Constants in macros carry the `U`/`UL` suffix: `1UL << 16`.
- No non-`static` global variables unless justified, and then declared `extern` in exactly one header.
- **Exception (FINAL):** linker-script symbols (`_sidata`, `_sdata`, `_edata`, `_sbss`, `_ebss`, `_estack`) and `main` are declared `extern` in the file that uses them (e.g. `startup.c`, `vectors.c`), not in a header.
- No `malloc` in the BSP.
- No recursion; keep stack size under control.

---

## 5. Error handling

- A function that can fail returns `int`: `0` = success, negative = error.
- Error codes are defined in `"lib/err.h"`: `ERR_INVAL`, `ERR_BUSY`, `ERR_TIMEOUT`, `ERR_NODEV`, `ERR_IO`, `ERR_NOSYS`; returned as `-ERR_INVAL`. **(FINAL)**
- Wrong parameters (programmer error): check with `BSP_ASSERT`, do **not** return an error silently. `BSP_ASSERT` is defined in `"lib/err.h"` and switched by `CONFIG_ASSERT` (in `config.h`). `bsp_assert_fail()` (`lib/src/err.c`) stores the file and line in RAM for the debugger and halts:
  ```c
  #ifdef CONFIG_ASSERT
  #define BSP_ASSERT(cond) \
      do { if (!(cond)) { bsp_assert_fail(__FILE__, __LINE__); } } while (0)
  #else
  #define BSP_ASSERT(cond) ((void)0)
  #endif
  ```
- Loops waiting for a hardware flag always have a timeout (loop counter), never a bare `while (!flag);`.

---

## 6. Interrupts and synchronization

- The lower-half takes **no** locks and knows nothing about the RTOS.
- Critical sections use `critical_enter()` / `critical_exit()` (PRIMASK), saving and restoring state so they nest safely.
- Interrupt priority (upper 4 bits): PendSV and SysTick = **lowest (0xF0)**; real-time interrupts (encoder, IMU) are higher; the priority table lives in `config.h` (`CONFIG_` macros).
- PendSV and SysTick priorities are set with `scb_set_exception_priority()`; `nvic_set_priority()` is for external IRQs only. Priority grouping lives in the SCB (`scb_set_priority_grouping()`), not in `nvic.c`.
- Interrupt handlers stay short: read/clear flags, push data, return.
- The dispatch mechanism is described in `docs/ARCHITECTURE.md`.

---

## 7. Formatting and comments

- Indent 4 spaces, no tabs. Maximum 100 columns. **(FINAL)** `{` always on its own line (Allman) for function definitions and for `if/for/while/switch/struct` alike. A single statement after `if/for/while` still needs `{}`.
- `.clang-format` fixes the style (no manual arguments; needs clang-format >= 14). Before committing, `clang-format --dry-run --Werror` over `arch/`, `chip/`, `config/` and `lib/` must print nothing.
- **(FINAL)** All code, comments and documents (`docs/`, including this file) are written in **English**.
- **(FINAL)** Minimal comments: comment only when it adds real information (explain **why**, never restate what the code does). No comments scattered everywhere.
- **(FINAL)** Exception to minimal comments: a numeric constant that is a frequency, time, size or baud rate and has more than 4 digits carries a trailing comment with the value in readable units, so nobody has to count zeros: `8000000UL /* 8 MHz */`, `0x10000UL /* 64 KB */`, `115200UL /* 115.2 kbaud */`.
- **(FINAL)** The first comment line of every `.c`, `.h` and `.ld` file is its full path from the repository root and nothing else, e.g. `/* arch/arm/cortex-m3/include/arch/nvic.h */`. The comment is followed by one blank line. This rule does not apply to the `Makefile`.

---

## 8. Bit layouts

### 8.1 GPIO `cfgset` (16-bit, stored in `uint32_t`; modelled on NuttX F10x)

```
bit:  15 14 13 12 11 10  9  8  7  6  5  4  3  2  1  0
       O  F  F  S  S  X  .  .  V  P  P  P  B  B  B  B
```

| Bit | Field | Macro | Meaning |
|---|---|---|---|
| 15 | O | `GPIO_CFG_INPUT` | 1 = input, 0 = output or AF |
| 14–13 | FF | `GPIO_CFG_CNF_*` | CNF, maps directly to CNFy in CRL/CRH |
| 12–11 | SS | `GPIO_CFG_MODE_*` | MODE: input or output speed (10/2/50 MHz), maps to MODEy |
| 10 | X | `GPIO_CFG_EXTI` | Reserved for EXTI (input). Unused until `exti.c` is written |
| 9–8 | – | – | Reserved, must be 0 |
| 7 | V | `GPIO_CFG_OUTPUT_SET` | Output: initial level. Input: 1 = pull-up, 0 = pull-down |
| 6–4 | PPP | `GPIO_CFG_PORT_*` | Port A=0 … D=3 (the C8T6 has only A–D); values 4–7 are invalid |
| 3–0 | BBBB | `GPIO_CFG_PIN_*` | Pin number 0–15 |
| 31–16 | – | – | Reserved, must be 0 |

- The `GPIO_CFG_` prefix avoids clashes with register field macros (`GPIO_CRL_*`).
- Writing CRL/CRH: `nibble = MODE | (CNF << 2)`.
- **(FINAL)** AFIO remap is **not** part of `cfgset`: a `cfgset` describes one pin only. Remap is a peripheral-wide setting (it moves every pin of that peripheral), applied by the peripheral driver through `afio_*`.
- **(FINAL)** A pin and its remap are defined **as a pair, side by side**, in the board pin definition, so one cannot be changed without the other:
  ```c
  #define BOARD_USART1_TX      /* cfgset: PB6, AF push-pull, 50 MHz */
  #define BOARD_USART1_RX      /* cfgset: PB7, input */
  #define BOARD_USART1_REMAP   AFIO_REMAP_USART1
  ```
  The peripheral driver receives both and applies the remap, then calls `gpio_config()` for each pin.
- Board pins are defined once, as constants composed from the macros above.

### 8.2 RCC peripheral ID (`rcc_enable(id)`)

```
bit:  6 5 | 4 3 2 1 0
      BUS |   BIT
```

| Field | Bits | Meaning |
|---|---|---|
| BIT | 4–0 | Bit position in the ENR/RSTR register |
| BUS | 6–5 | 0 = AHB, 1 = APB1, 2 = APB2 |

- The ID macro is `RCC_ID(bus, bit)`. `BUS_AHB`, `BUS_APB1`, `BUS_APB2` and `RCC_ID` are defined in `"chip/peripheral_id.h"`, together with the peripheral IDs.
- The BUS field selects the register: ENR = AHBENR / APB1ENR / APB2ENR; RSTR = APB1RSTR / APB2RSTR.
- **AHB has no RSTR**: `rcc_reset()` with an AHB ID returns `-ERR_NOSYS`.
- Examples (re-check against RM0008 when writing for real): `RCC_USART1 = RCC_ID(BUS_APB2, 14)`, `RCC_TIM2 = RCC_ID(BUS_APB1, 0)`, `RCC_DMA1 = RCC_ID(BUS_AHB, 0)`.
- A peripheral without an enable bit (e.g. the RTC uses other bits in BDCR) is handled separately in `rtc.c`, not with this ID.

---

## 9. Build

- Toolchain: `arm-none-eabi-gcc`. Base flags: `-mcpu=cortex-m3 -mthumb -std=gnu11 -ffreestanding -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fno-common`.
- Link: `-Wl,--gc-sections -nostartfiles`, plus `-Wl,-Map`.
- Debug: `-Og -g3`; Release: `-O2 -g`.
- Every build prints the size (`arm-none-eabi-size`).
- Targets: `all`, `clean`, `flash`, `debug`, `size`, `disasm`.
- One `Makefile` at the repository root. Split it into included fragments only when it grows past ~200 lines.
- Include paths: `-I<layer>/include` for each layer, so headers resolve as `"arch/..."`, `"chip/..."`, `"lib/..."`. Plus `-include config/config.h`.

---

## 10. Procedure for a new peripheral

1. Write `<peri>_regs.h` (every register, `_POS`/`_MSK`).
2. Write `<peri>.h` (API) first, then `<peri>.c`. Follow the shape of the reference peripheral (see `docs/ARCHITECTURE.md`).
3. Add the `.c` file to the `Makefile`.
4. Tick the Definition of Done (section 1.1) and update `docs/ROADMAP.md`.
