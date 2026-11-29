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
  - AFIO: event output (`AFIO_EVCR`), `AFIO_MAPR2` (TIM9..14, FSMC: not on the C8T6), the `AFIO_MAPR` remaps whose pins the LQFP48 lacks (USART2, USART3, TIM1 full, TIM3 full, TIM4, CAN on PD0/PD1, PD01) and the high-density bits 20:16. `SWJ_CFG = 100` is refused.
  - SPI slave mode and SPI multi-master NSS input (SPI is master only; RM0008 Table 25 slave pin modes are not mapped).
  - GPIO configuration lock (`GPIOx_LCKR`). The register stays in the struct; no field macros, no API.
  - USART: send break (`SBK`), mute mode (`RWU`, `WAKE`, `ADD`), LIN (`LINEN`, `LBDL`, `LBDIE`, `LBD`), synchronous mode and the CK pin (`CLKEN`, `CPOL`, `CPHA`, `LBCL`), hardware flow control (`CTSE`, `RTSE`, `CTSIE`, `CTS`), single-wire half-duplex (`HDSEL`), IrDA (`IREN`, `IRLP`), smartcard (`SCEN`, `NACK`, 0.5 and 1.5 stop bits) and `USART_GTPR`. Interrupts and DMA are not out of scope: they come in M4.
  - EXTI: event mode (`EXTI_EMR`, wake-up from `WFE`) and lines 16..18 (PVD and RTC alarm are out of scope; USB wake-up is added with USB in M6). Only GPIO lines 0..15 have field macros and an API.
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
| Registers (one block per file) | `hardware/<peri>_regs.h` | `chip/hardware/gpio_regs.h`, `arch/hardware/scb_regs.h` |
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
| `toggle` | Invert an output (e.g. `gpio_toggle(cfgset)`): one write that touches only that output |
| `reset` | Reset a peripheral or the system to its reset state (e.g. `rcc_reset(id)`) |
| `wait_<x>` | Poll a hardware flag with a timeout; `static` helpers only, returns `0` or `-ERR_TIMEOUT` |
| `attach` / `detach` | Register / unregister an interrupt handler: `irq_attach()` / `irq_detach()`, and `exti_attach()` / `exti_detach()` for one EXTI line (see ARCHITECTURE.md) |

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

  /* chip/hardware/gpio_regs.h */
  #define GPIOA       ((gpio_regs_t *)GPIOA_BASE)
  ```
- Core registers (SCB, NVIC, SysTick) are fixed by ARM (PM0056) and identical on every Cortex-M3; their `_BASE` is defined in their own `arch/hardware/<blk>_regs.h`, since arch may not include `chip/memmap.h`.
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
- **(FINAL)** A switch is written `#define CONFIG_X 1`, tested only with `#ifdef` / `#if defined(CONFIG_X)`, and turned off by deleting (or commenting out) the line, never by `0`: `#ifdef` treats `#define CONFIG_X 0` as on. `-Wundef` makes any `#if` on an undefined macro a build error.
- `config.h` is **force-included** into every source file by the Makefile (`-include config/config.h`). No file `#include`s it. Reason: a file that forgot the include would silently see every `#ifdef CONFIG_X` as false.
- Peripheral enable switches: `CONFIG_STM32_<PERI>`, e.g. `CONFIG_STM32_USART1`, `CONFIG_STM32_TIM2`.
- Values: `CONFIG_HSE_FREQ_HZ`, `CONFIG_SYSCLK_HZ`, `CONFIG_TICK_RATE_HZ`. Switches: `CONFIG_ASSERT`.
- `arch/` does not read configuration values (frequencies, rates); it receives them as function parameters (e.g. `systick_init(cpu_hz, tick_hz)`).

### 2.8 Includes and include guards (FINAL)
- Project headers are included **with their namespace** and in quotes: `#include "arch/nvic.h"`, `#include "chip/irq.h"`, `#include "lib/err.h"`. Standard headers use angle brackets: `#include <stdint.h>`.
- Order: standard headers, one blank line, project headers. Each group is sorted alphabetically.
- The guard is the namespaced include path in uppercase, with `/` and `.` replaced by `_`: `"arch/nvic.h"` → `ARCH_NVIC_H`, `"chip/hardware/gpio_regs.h"` → `CHIP_HARDWARE_GPIO_REGS_H`, `"lib/err.h"` → `LIB_ERR_H`.
- Exception: `config/config.h` uses `PROJECT_CONFIG_H`, because `CONFIG_` is reserved (2.1).
- **(FINAL)** A public API header includes its `hardware/<peri>_regs.h` only when its prototypes
  take that header's field value macros (`rcc.h`, `flash.h`, `afio.h`, `exti.h`, `scb.h`). Otherwise
  it does not, so code using the API does not see the register struct.
- **(FINAL)** A `.c` file includes every header whose names it uses directly (its own API header,
  its register header, `arch/reg.h`, ...) and does not rely on another header pulling it in.
  Field value macros that an API takes as arguments count as part of that API: `clock.c` passes
  `RCC_CFGR_*` to `rcc_set_ppre1()` and needs only `"chip/rcc.h"`. A file that touches the
  registers (`RCC->CFGR`) includes the register header itself.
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
- Constants in macros carry the `U`/`UL` suffix: `1UL << 16`. Exception: the `ERR_*` codes are plain `int`, because they are returned negated (`-ERR_INVAL`).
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
- Priorities are passed as the **raw register byte** (same unit as `BASEPRI`), already shifted: level 5 is `0x50`, not `5`. The low `8 - CHIP_NVIC_PRIO_BITS` bits must be zero; `nvic_set_priority()` and `scb_set_exception_priority()` assert this, because the hardware silently drops them (`0x05` would become `0x00`, the highest priority).
- PendSV and SysTick priorities are set with `scb_set_exception_priority()`; `nvic_set_priority()` is for external IRQs only. Priority grouping lives in the SCB (`scb_set_priority_grouping()`), not in `nvic.c`.
- Interrupt handlers stay short: read/clear flags, push data, return.
- The dispatch mechanism is described in `docs/ARCHITECTURE.md`.

---

## 7. Formatting and comments

- Indent 4 spaces, no tabs. Maximum 100 columns. **(FINAL)** `{` always on its own line (Allman) for function definitions and for `if/for/while/switch/struct` alike. A single statement after `if/for/while` still needs `{}`.
- `.clang-format` fixes the style (no manual arguments; needs clang-format >= 14). Before committing, `clang-format --dry-run --Werror` over `arch/`, `chip/`, `config/` and `lib/` must print nothing.
- **(FINAL)** All code, comments and documents (`docs/`, including this file) are written in **English**.
- **(FINAL)** ASCII only in code and comments.

### 7.1 Comments (FINAL)

Based on the commenting rules of the Linux kernel style, without kernel-doc tags. Comments are
written for someone who reads only the code: the project is published without the vendor
manuals and without the history of the decisions.

**Content.** Explain *what a caller must know* (in headers) or *why* (in `.c` files); never
restate the code. Never name a document, a section, table, figure or page number, an erratum ID,
another project (NuttX, CMSIS, HAL) or a file in `docs/`. Register and field names are enough to
look things up; reasoning and history belong in `docs/`.

**Syntax.** Only `/* ... */`, never `//`. A multi-line block starts every continuation line with
` * ` and closes with ` */` on the last text line (clang-format keeps it that way).

There are exactly six kinds of comment:

| Kind | Where | Form | Example |
|---|---|---|---|
| Path | first line of every `.c`, `.h`, `.ld` | the full path from the repository root, then one blank line | `/* chip/stm32f103/src/exti.c */` |
| Section | above a group of definitions | the name only, no period | `/* SPI1 */`, `/* RCC_CR */`, `/* PLL */` |
| API | public header, above a function, a macro or a group of related ones | full sentences with periods: what it does for the caller, ordering and preconditions | `/* Call once, after irq_init(). */` |
| Error | trailing, on a prototype that returns `int` | `-ERR_<X> <condition>`, no period; several separated by `;` | `/* -ERR_BUSY if already attached */` |
| Why | `.c`, on the line above the statement | full sentences with periods | `/* ODR before the mode, so a new output never shows the previous level. */` |
| Note | trailing, on a macro, member or statement | a short lowercase fragment, no period | `/* 8 MHz */`, `/* 0x14, rc_w1 */` |

**Register headers (`<peri>_regs.h`).**
- At most one note under the includes, for a chip peripheral: access width and clock, e.g.
  `/* 32-bit access only; clock: RCC_AFIO. */`. Core registers (arch) need none: the member
  types show the width.
- Every struct member, `RESERVED<N>` included, has a note with its offset: `/* 0x14 */`. The
  access type, when it is not plain read/write, follows the offset: `write-only`, `read-only`,
  `rc_w1`, `rc_w0`; then `out of scope` when it applies. Example:
  `volatile uint32_t PR; /* 0x14, rc_w1, undefined at reset */`.
- Each register's field macros start with a section comment that is the register name only:
  `/* EXTI_PR */`. Behaviour the code must respect goes in the note of the member or of the field
  macro it concerns, or as a *why* comment in the `.c` that relies on it.

**Public headers.** Every public function is covered by an API comment, its own or its group's.
The exceptions are the obvious getters and setters inside a group whose comment already says
what they act on. Arguments that take register field values name the macros: `sw: RCC_CFGR_SW_*`.

**Numbers.** A frequency, time, size or baud rate with more than 4 digits carries a note with
the value in readable units, so nobody has to count zeros: `8000000UL /* 8 MHz */`,
`0x10000UL /* 64 KB */`, `115200UL /* 115.2 kbaud */`.

**Names that differ from the manual.** Code uses the correct name or bit, and the difference is
recorded here, not in the code:
- `SCB_ICSR_RETTOBASE`: the Cortex-M3 programming manual misspells it `RETOBASE`.
- `SCB_CFSR_IACCVIOL` is bit 0: the Cortex-M3 programming manual prints bit 1 (a typo; `DACCVIOL`
  is bit 1).

---

## 8. Bit layouts

### 8.1 GPIO `cfgset` (16-bit, stored in `uint32_t`; NuttX F10x layout, except bits 10..8)

```
 bit:  15 | 14 13 | 12 11 | 10 |  9  8 |  7 |  6  5  4 |  3  2  1  0
      ----+-------+-------+----+-------+----+----------+------------
        O |  CNF  | MODE  |  0 |  R  F |  V |   PORT   |    PIN
        |     |      |            |  |    |      |           |
        |     |      |            |  |    |      |           +-- 0..15
        |     |      |            |  |    |      +-------------- 0=A 1=B 2=C 3=D
        |     |      |            |  |    +--------------------- output: initial level; input with CNF=10: 1 = pull-up, 0 = pull-down
        |     |      |            |  +-------------------------- input: EXTI line PIN on the falling edge
        |     |      |            +----------------------------- input: EXTI line PIN on the rising edge
        |     |      +------------------------------------------ MODEy: 00 input; output 01=10 MHz, 10=2 MHz, 11=50 MHz
        |     +------------------------------------------------- CNFy; meaning depends on O (table below)
        +------------------------------------------------------- 1 = input, 0 = output or alternate function
```

| Bit | Field | Macros | Meaning |
|---|---|---|---|
| 15 | O | `GPIO_CFG_INPUT`, `GPIO_CFG_OUTPUT` (0) | 1 = input, 0 = output or alternate function |
| 14–13 | CNF | input: `GPIO_CFG_CNF_ANALOG` (00), `_INFLOAT` (01), `_INPULLDOWN` (10), `_INPULLUP` (10 + V); output: `GPIO_CFG_CNF_OUTPP` (00), `_OUTOD` (01), `_AFPP` (10), `_AFOD` (11) | Copied to CNFy in CRL/CRH |
| 12–11 | MODE | `GPIO_CFG_MODE_INPUT` (00), `_10MHZ` (01), `_2MHZ` (10), `_50MHZ` (11) | Copied to MODEy |
| 10 | – | – | Must be 0 |
| 9 | R | `GPIO_CFG_EXTI_RISING` | Input only: EXTI line PIN triggers on the rising edge |
| 8 | F | `GPIO_CFG_EXTI_FALLING` | Input only: EXTI line PIN triggers on the falling edge. `GPIO_CFG_EXTI_BOTH` = R \| F |
| 7 | V | `GPIO_CFG_OUTPUT_SET` | Output: initial level. Input pull: 1 = up, 0 = down |
| 6–4 | PORT | `GPIO_CFG_PORTA` … `GPIO_CFG_PORTD` | Port A=0 … D=3 (the C8T6 has only A–D); values 4–7 are invalid |
| 3–0 | PIN | `GPIO_CFG_PIN0` … `GPIO_CFG_PIN15` | Pin number 0–15 |
| 31–16 | – | – | Must be 0 |

- **(FINAL)** `GPIO_CFG_CNF_INPULLUP` already contains `GPIO_CFG_OUTPUT_SET` (pull-up is selected through ODR on the F1), so a pin definition never sets V by hand for a pull-up.
- **(FINAL)** `gpio_config()` checks the encoding with `BSP_ASSERT`: PORT <= D; bit 10 and bits 31–16 are 0; input ⇒ MODE = 00 and CNF ≠ 11 (reserved); output or AF ⇒ MODE ≠ 00; R/F only with a digital input (not analog: the input Schmitt trigger is off).
- **(FINAL)** When R or F is set, `gpio_config()` calls `exti_config(line, exti, rising, falling)` after the pin mode, passing the PORT field as `exti` (same encoding as `AFIO_EXTICR1_EXTI_PA..PD`): it selects the port of the line in `AFIO_EXTICR` and writes `EXTI_RTSR`/`EXTI_FTSR`. It does **not** unmask the line: a `cfgset` cannot carry the callback, and an unmasked line without one would end in `irq_unhandled()`. `exti_attach()` unmasks it. This differs from NuttX, where the pinset bit only routes AFIO and the edges are arguments of `stm32_gpiosetevent()`.
- **(FINAL)** `exti_config()` asserts that a line already in use (a trigger bit set) is not taken by another port: PA0 and PB0 share line 0.
- **(FINAL)** `gpio_config()` enables the clock of the pin's port itself (`rcc_enable(RCC_GPIOx)`, harmless when already on), so no caller can forget it.
- **(FINAL)** `gpio_config()` writes the initial level (ODR, through BSRR/BRR) **before** CRL/CRH, so a pin switched to output (from input or from AF) never shows a glitch. NuttX does the same for F2/F4 (value before MODER) but not for F1, where its shared ODR tail comes after the CRL/CRH write.
- **(FINAL)** `gpio_deinit()` returns the pin to its reset state: CRL/CRH first (input floating), then its ODR bit cleared through BRR. If `AFIO_EXTICR` routes line PIN to this port, it then clears the line's edges (`exti_config(line, exti, false, false)`), so another port can take the line; a callback stays attached until `exti_detach()`. Only PORT and PIN of the argument are used.
- **(FINAL)** `gpio_config()` read-modify-writes CRL/CRH, which hold 8 pins each, and takes no critical section. It must not run concurrently with another configuration of the same half-port: call it at initialisation, before interrupts and the RTOS start. `gpio_write()` / `gpio_read()` use BSRR/IDR and are always safe. `gpio_toggle()` reads ODR then writes BSRR: it never disturbs other pins, but a concurrent write to the **same** pin between the two can be undone.
- The `GPIO_CFG_` prefix avoids clashes with register field macros (`GPIO_CRL_*`).
- Writing CRL/CRH: `nibble = MODE | (CNF << 2)`.
- **(FINAL)** AFIO remap is **not** part of `cfgset`: a `cfgset` describes one pin only. Remap is a peripheral-wide setting (it moves every pin of that peripheral).
- **(FINAL, remap scheme from NuttX)** One `config.h` value per remap field decides **both** the pins and the `AFIO_MAPR` bits, so they cannot disagree:
  1. `config.h`: the macro name is the RM0008 field name and its value is the field value, e.g. `#define CONFIG_STM32_TIM2_REMAP 1` (01: CH1 PA15, CH2 PB3), `#define CONFIG_STM32_SWJ_CFG 2` (SWD only). A missing line means 0 (default pins), except `SWJ_CFG`, which defaults to 2. These are values, not on/off switches (§2.7).
  2. `chip/pinmap.h` selects every pin `cfgset` of the peripheral with the same value (`#if AFIO_USART1_REMAP == 1` → PB6/PB7, else PA9/PA10), from RM0008 §9.3. Drivers use these pin macros and never choose pins themselves.
  3. `afio_init()` writes `AFIO_MAPR` **once, whole, without reading it**: `SWJ_CFG` is write-only and reads back undefined (RM0008 §9.4.2). Values that do not exist, need pins the LQFP48 lacks, or need JTAG pins while JTAG is on, fail with `#error`. `SWJ_CFG = 100` (debugger off) is refused.
  4. `main()` calls `afio_init()` right after `clock_init()` and before any `gpio_config()`, so no pin is ever configured on the old mapping. Drivers never touch `AFIO_MAPR`.
- Differences from NuttX: one value per field instead of one switch per remap variant; `AFIO_MAPR` is written once (NuttX's `stm32_lowsetup()` also read-modify-writes it before `stm32_gpioinit()`), and the debug default keeps SWD (NuttX's default disables JTAG and SWD).

### 8.2 Peripheral pin map (`chip/pinmap.h`, FINAL)

- One `cfgset` macro per peripheral signal, named `GPIO_<PERI>_<SIGNAL>` as in NuttX: `GPIO_USART1_TX`, `GPIO_I2C1_SCL`, `GPIO_ADC12_IN0`. A timer channel has two: `GPIO_TIMx_CHyOUT` (AF push-pull) and `GPIO_TIMx_CHyIN` (input floating).
- The pin comes from the effective remap value (`AFIO_<PERI>_REMAP`, `chip/afio.h`); the GPIO mode comes from RM0008 Tables 22–33.
- Default output speed: 10 MHz for USART, CAN, I2C and timer outputs; 50 MHz for SPI. A board changes it with `GPIO_CFG_SET_MODE(cfgset, mode)`, never by rewriting the `cfgset` (that would lose the remap).
- Inputs use pull-up where RM0008 allows it (USART RX/CTS, CAN RX, SPI MISO), so an unplugged line idles high; timer inputs stay floating; ADC inputs are analog.
- Not mapped: USB DM/DP (taken over automatically when USB is on, RM0008 Table 29), software NSS (a plain GPIO), signals whose pin the LQFP48 lacks (TIM3_ETR on PD2, TIM4_ETR on PE0).
- `chip/pinmap.h` does not check conflicts between peripherals sharing a pin; the board pin file does.

### 8.3 RCC peripheral ID (`rcc_enable(id)`)

```
bit:  6 5 | 4 3 2 1 0
      BUS |   BIT
```

| Field | Bits | Meaning |
|---|---|---|
| BIT | 4–0 | Bit position in the ENR/RSTR register |
| BUS | 6–5 | 0 = AHB, 1 = APB1, 2 = APB2 |

- The ID macro is `RCC_ID(bus, bit)`. `BUS_AHB`, `BUS_APB1`, `BUS_APB2` and `RCC_ID` are defined in `"chip/rcc.h"`, together with the peripheral IDs.
- The BUS field selects the register: ENR = AHBENR / APB1ENR / APB2ENR; RSTR = APB1RSTR / APB2RSTR.
- **AHB has no RSTR**: `rcc_reset()` with an AHB ID returns `-ERR_NOSYS`.
- Examples (re-check against RM0008 when writing for real): `RCC_USART1 = RCC_ID(BUS_APB2, 14)`, `RCC_TIM2 = RCC_ID(BUS_APB1, 0)`, `RCC_DMA1 = RCC_ID(BUS_AHB, 0)`.
- A peripheral without an enable bit (e.g. the RTC uses other bits in BDCR) is handled separately in `rtc.c`, not with this ID.

### 8.4 USART (FINAL)

- One driver for USART1..3 (same register layout). The instance is `usart_id_t`:
  `USART_ID_1`, `USART_ID_2`, `USART_ID_3`, an index into the driver's tables of register pointers,
  RCC ids, TX/RX `cfgset`s and kernel clock (PCLK2 for USART1, PCLK1 for USART2/3). An enum, not the
  register pointer, so callers never see `usart_regs_t`.
- Configuration is a `usart_cfg_t` whose members are named after the fields they set and take
  their value macros: `baud` (bit/s), `m` (`USART_CR1_M_8BIT`/`_9BIT`), `pce` (parity on),
  `ps` (`USART_CR1_PS_EVEN`/`_ODD`), `stop` (`USART_CR2_STOP_1`/`_2`), `te`, `re`.
  Parity takes the MSB of the frame: 8 data bits with parity need `m = USART_CR1_M_9BIT`, and
  `m = USART_CR1_M_8BIT` with parity gives 7 data bits (the driver masks the parity bit out of the
  received byte). 9 data bits without parity are not supported: bytes are `uint8_t`.
- `usart_config()` checks the baud rate first: `BRR = round(fck / baud)`, with `fck` from
  `clock_get_pclk1/2()`; a `BRR` below 16 or above 0xFFFF returns `-ERR_INVAL` and touches
  nothing. It then enables the instance clock, writes CR1 = 0, BRR, CR2, CR3, CR1 and sets `UE`
  last, and only then configures the TX pin (when `te`) and the RX pin (when `re`) from
  `chip/pinmap.h`: the enabled transmitter already holds TX high, so the line never glitches low.
  Call it while the instance is idle.
- Polling only (M2). `usart_write()` waits for `TXE` before each byte and returns once the last
  byte is in the data register; it does not wait for `TC`. `usart_read()` waits for `RXNE`, reads
  `SR` once and then `DR`: that pair also clears `ORE`, `NE`, `FE`, `PE`, so the error flags are
  taken from the same `SR` read. The byte is always returned; the call returns `-ERR_IO` if one
  of those flags was set. Waiting for `RXNE` first also avoids the erratum where `PE` sets again
  after an early clear.
- Every wait is bounded by a loop count computed in `usart_config()`: 4 frames of 12 bits in HCLK
  cycles (`4 * 12 * HCLK / baud`). An iteration takes at least one cycle, so the bound lasts at
  least 4 frame times at any baud rate. A bound that runs out returns `-ERR_TIMEOUT`; for
  `usart_read()` this means "no byte arrived", so callers poll `usart_get_rxne()` first.
- `usart_deinit()` waits for `TC` (so the last byte leaves the pin), resets and stops the
  instance clock, and returns its TX/RX pins to their reset state.

---

## 9. Build

- Toolchain: `arm-none-eabi-gcc`. Base flags: `-mcpu=cortex-m3 -mthumb -std=gnu11 -ffreestanding -Wall -Wextra -Wundef -Werror -ffunction-sections -fdata-sections -fno-common`.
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
