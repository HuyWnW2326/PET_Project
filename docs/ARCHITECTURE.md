# ARCHITECTURE.md — STM32F103C8T6 BSP → uC/OS-II → self-balancing robot

This document says **where code goes and how the parts connect**. How code is written is in
`docs/CODING_STANDARD.md`; progress is in `docs/ROADMAP.md`.
Same rule as the coding standard: change this document first, then the code.

---

## 1. Goal

1. A bare-metal BSP for the STM32F103C8T6 written from RM0008 / PM0056 (no CMSIS/HAL).
2. Port uC/OS-II on top of it.
3. Run a self-balancing robot application on uC/OS-II.

---

## 2. Directory layout

Every layer has the same shape: `include/<namespace>/` for public headers and `src/` for sources.
The extra namespace directory is what makes `#include "arch/nvic.h"` work.

Current:

```
Makefile                         single build file for the whole project
CLAUDE.md                        entry point for AI-assisted sessions
config/config.h                  all CONFIG_* macros, force-included everywhere
arch/arm/cortex-m3/
    include/arch/                reg.h irq.h scb.h nvic.h systick.h
    include/arch/hardware/       scb_regs.h nvic_regs.h systick_regs.h
    src/                         scb.c nvic.c systick.c irq.c
chip/stm32f103/
    include/chip/                chip.h (contract with arch), irq.h, memmap.h, pinmap.h, <peri>.h
    include/chip/hardware/       <peri>_regs.h
    src/                         startup.c vectors.c <peri>.c
    ld/                          stm32f103c8.ld
lib/
    include/lib/                 err.h
    src/                         err.c (bsp_assert_fail)
docs/                            ARCHITECTURE.md CODING_STANDARD.md ROADMAP.md
```

Added only when the matching milestone starts (see ROADMAP.md), with the same shape:

```
tools/                           openocd / gdb scripts (M0)
os/ucos-ii/                      kernel (unchanged third-party code) + Cortex-M3 port (M3)
drivers/include/drivers/         external ICs and upper-half (OS-facing) drivers (M4/M5)
board/<name>/include/board/      pin map, IRQ priority table (M5)
app/<name>/                      applications: blinky, balance_car
```

The top of `include/<namespace>/` holds what users of a layer include: driver APIs and facts
about the chip. `hardware/` holds the register maps, which drivers include and users normally do
not (CODING_STANDARD §2.8). A file is created only when its ROADMAP item starts: no empty
placeholders (`critical.h`/`critical.c` come with the critical section, `dbgmcu*` with DBGMCU).

Deliberately **not** present until needed: fault handler file (faults fall into `Default_Handler`),
host unit tests, split makefiles.

---

## 3. Layers and include rules

> **Pending discussion:** the dependency order of the upper layers (`drivers`, `board`, `os`,
> `app`). The rules for `arch`, `chip`, `lib` and `config` below are final.

| Layer | Holds | May include |
|---|---|---|
| `config` | `CONFIG_*` macros only | nothing; force-included into every file |
| `lib` | hardware-independent code: error codes, assert, later PID / filters / ring buffer | `lib/*` and standard headers only |
| `arch` | the **Cortex-M3 core**, usable for any M3 chip: SCB, NVIC, SysTick, IRQ dispatch, critical section, register helpers; later the context switch | `arch/*`, `lib/*`, and **only** `chip/chip.h` from the chip |
| `chip` | everything tied to the **F103**: linker script, startup, vector table, peripheral registers and lower-half drivers | `arch/*`, `chip/*`, `lib/*` |

- **Contract between arch and chip:** `chip/chip.h` holds the facts the core needs about the
  chip (`CHIP_NIRQS`, `CHIP_NVIC_PRIO_BITS`). It is the only chip header arch may include, and it
  includes nothing itself. Any new chip must provide it.
- `chip/` is the **lower-half**: it talks to registers directly and knows nothing about the RTOS.
  `drivers/` (later) is the **upper-half**: buffering, blocking calls, OS objects.
- Frequencies and rates reach `arch` as function parameters (`systick_init(cpu_hz, tick_hz)`),
  never through `CONFIG_*`, because the core does not know the chip's clock tree.

---

## 4. Boot sequence

1. The core loads SP from `g_vectors[0]` (`_estack`) and jumps to `Reset_Handler` (`startup.c`).
2. `Reset_Handler` copies `.data` from Flash to RAM and zeroes `.bss`.
3. `Reset_Handler` calls `main()`. Nothing else runs before `main()`: the startup code only builds
   the C environment. The chip is still on HSI 8 MHz with the reset values of every register.
4. **(FINAL)** `main()` calls `clock_init()` first, before any driver, and handles its return
   value. On `-ERR_TIMEOUT` (HSE or PLL did not start) the chip stays on HSI 8 MHz; there is no
   automatic fallback, and `clock_get_*()` still report the real frequencies.
5. `main()` calls `afio_init()` next: it writes `AFIO_MAPR` once from the `CONFIG_STM32_<FIELD>`
   values, before any pin is configured (CODING_STANDARD §8.1).
6. Then, in this order:

   | Call | Why here |
   |---|---|
   | `nvic_init()` | disables and un-pends every IRQ; anything enabled before it would be turned off again |
   | `irq_init()` | empties `g_irq_table` before any `irq_attach()` |
   | `exti_init()` | attaches and enables the 7 EXTI vectors; needs the two calls above |
   | board and drivers | `gpio_config()`, `exti_attach()`, driver inits; they may attach and enable their own IRQs |
   | `OSInit()`, first task, `OSStart()` (M3) | the SysTick tick is started inside the first task, not in `main()` |

   Only blocks with global, one-time state have an `_init()`. Per-pin or per-line work is a
   `config` or `attach` call made by whoever uses it (`gpio_config()` enables its port clock
   itself, so GPIO has no init).
7. If `main()` returns, the core loops forever.

An HSE failure after `clock_init()` cannot be detected (CSS is out of scope): the core stops with
SYSCLK. The IWDG, clocked by the independent LSI, is the recovery path once it is written.

### 4.1 Clock frequencies (FINAL)

- Frequencies are chosen **at build time** in `config/config.h` (`CONFIG_SYSCLK_HZ`, ...). Changing
  the clock while running is not supported.
- `clock_init()` derives the PLL multiplier, bus prescalers and Flash wait states from those
  values; values it cannot reach fail at compile time with `#error`.
- `clock_get_*()` (e.g. `clock_get_hclk()`, `clock_get_pclk1()`) compute the frequency **from the
  RCC registers**, not from `CONFIG_*`.
- **No driver hard-codes a frequency.** Every driver asks `clock_get_*()` in its init (baud rate,
  timer prescaler, I2C timing, SysTick reload), so a new `CONFIG_SYSCLK_HZ` needs no other edit.

---

## 5. Interrupt handling (FINAL: dispatch table, "option B")

Responsibilities are split over two arch files:

| File | Role |
|---|---|
| `nvic.c` / `"arch/nvic.h"` | NVIC registers only: enable, disable, pending, active, priority |
| `irq.c` / `"arch/irq.h"` | Software dispatch: handler table, `irq_attach()` / `irq_detach()`, `irq_common_handler()`, hooks |

- System exceptions (Reset, NMI, HardFault, MemManage, BusFault, UsageFault, SVC, DebugMon, PendSV, SysTick) point **directly** to their own handlers, with no dispatch.
- Every external IRQ (the 43 interrupts of the F103) points to **one common function**, `irq_common_handler`. It reads `SCB->ICSR` (VECTACTIVE), subtracts 16 to get the IRQ number, and calls `g_irq_table[n].handler(n, arg)`.
- `g_irq_table` is private to `irq.c` (`static`, sized `CHIP_NIRQS`); each entry holds a handler and an `arg` pointer. `vectors.c` includes `"arch/irq.h"` for `irq_common_handler` and does not declare it locally.
- The `irq` argument of every `irq_*` and `nvic_*` function counts external interrupts only (`IRQ_WWDG = 0`). The offset of 16 is applied in exactly one place: `irq_common_handler`, when it converts VECTACTIVE to an IRQ number.
- Registration uses `irq_attach(irq, handler, arg)` / `irq_detach(irq)`. Registering does **not** enable the interrupt; enabling is a separate call (`nvic_enable_irq`). Peripheral code calls these inside its init; it does not write its own `xxx_IRQHandler`.
- Handler type: `typedef int (*irq_handler_t)(int irq, void *arg);`
- IRQ with no registered handler: `irq_unhandled(irq)` (infinite loop, with a log if debug is enabled).
- Fault exceptions without a handler are weak aliases of `Default_Handler` (infinite loop; inspect with GDB). A dedicated fault handler is added only when needed.
- SysTick and PendSV are not dispatched. PendSV will be written in assembly when uC/OS-II is ported; until then it is a weak alias of `Default_Handler`. The other system handlers without an implementation (for example SVC) are weak aliases of `Default_Handler` too.
- `systick.c` provides a weak `SysTick_Handler` that increments `g_systick_ticks`; the RTOS port overrides it. `vectors.c` declares `SysTick_Handler` without an alias, so the weak definition is not shadowed.
- In `vectors.c` the table is `static const void *const g_vectors[]`, kept by the `used` attribute and the linker script's `KEEP`. Weak aliases and the section attribute use the file-local macros `WEAK_ALIAS(target)` and `ISR_VECTOR_SECTION`.

Flow of one external interrupt:

```
peripheral IRQ → g_vectors[16 + n] = irq_common_handler        (irq.c)
               → irq_enter_hook()
               → g_irq_table[n].handler(n, arg)                 (registered by the peripheral's init)
               → irq_exit_hook()
```

---

## 6. uC/OS-II integration points

The BSP stays independent of the OS; the port plugs in through these points only:

| Point | Defined in | Default | uC/OS-II port |
|---|---|---|---|
| `irq_enter_hook()` / `irq_exit_hook()` | `irq.c` (weak) | empty | `OSIntEnter()` / `OSIntExit()` |
| `SysTick_Handler` | `systick.c` (weak) | tick counter | `OSTimeTick()` |
| `PendSV_Handler` | `vectors.c` (weak alias) | `Default_Handler` | context switch (assembly) |
| PendSV / SysTick priority | `scb_set_exception_priority()` | — | lowest (0xF0) |
| Tick rate | `CONFIG_TICK_RATE_HZ` | 1000 | `OS_TICKS_PER_SEC` |

---

## 7. Reference peripheral

**RCC** (`hardware/rcc_regs.h`, `rcc.h`, `rcc.c`) is the reference shape. Every later peripheral copies
its structure: file order, header layout, naming, how registers are touched and how errors are
returned. What RCC cannot show (several instances, an interrupt handler) is fixed by the first
peripheral that needs it (GPIO for instances, EXTI/USART for interrupts) and added here.

**Several instances (fixed by GPIO):** the driver keeps two `static const` tables indexed by the
instance number, `g_<peri>_ports[]` (the `<peri>_regs_t *` pointers) and `g_<peri>_rcc_ids[]`
(the `RCC_<INST>` ids); a small `static` helper turns the caller's argument into that index and
checks it with `BSP_ASSERT`. The driver's configuration call enables the instance clock itself.

**Interrupts behind a shared vector (fixed by EXTI):** `irq_attach()` holds one handler per
vector, so the driver owns the vectors and the user never calls `irq_attach()` for them:

```
vector → irq_common_handler → g_irq_table[IRQ_EXTI9_5] = exti_isr   (attached once, exti_init)
       → exti_isr reads EXTI_PR & EXTI_IMR of its group, clears each bit (write 1, never RMW)
       → g_exti_lines[line].cb(line, arg)                           (stored by exti_attach)
```

- `exti_init()` attaches the same `static` dispatcher `exti_isr` to the 7 EXTI vectors
  (`IRQ_EXTI0`..`IRQ_EXTI4`, `IRQ_EXTI9_5`, `IRQ_EXTI15_10`), clears `EXTI_PR` (undefined at reset)
  and enables the 7 vectors in the NVIC. `EXTI_IMR` (0 at reset) keeps every line closed, so
  enabling the vectors early is harmless; the per-line gate is IMR, the per-vector gate is the NVIC.
  `main()` calls it after `irq_init()` and `afio_init()`.
- The dispatcher derives the lines of its group from the `irq` argument, so no `arg` is needed.
  It clears a pending bit **before** calling the callback, so the callback never touches EXTI and
  the bit is gone before the handler returns.
- `exti_attach(line, cb, arg)` stores the callback first, then clears the line's pending bit, then
  sets its IMR bit; `exti_detach(line)` clears IMR first, then the pending bit, then the callback. Neither takes a lock
  (read-modify-write of IMR): same rule as `gpio_config()`, call them at initialisation or from one
  context only.
- The callback type is `exti_cb_t`: `void (*)(uint32_t line, void *arg)`.
- Priorities stay per vector: the board sets them with `nvic_set_priority(IRQ_EXTI9_5, ...)`.
