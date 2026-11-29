# ROADMAP.md

Milestones are vertical: each ends with something running on the real board.
Status codes: `-` not started · `WIP` in progress · `SW` builds clean, not run · `HW` verified on hardware (= done, see CODING_STANDARD 1.1).

Current milestone: **M2** (M1 code written; M0 linking and flashing deferred, so nothing has run on hardware yet)

---

## M0 — Toolchain and boot
| Item | Status | Notes |
|---|---|---|
| Makefile: compile | SW | |
| Makefile: link, `.elf/.bin/.map`, size | - | |
| Makefile: `flash`, `debug` (openocd + gdb) | - | scripts in `tools/` |
| Linker script | SW | never linked yet |
| `startup.c` | SW | |
| `vectors.c` | SW | |
| Blinky on PC13 (bluepill LED) | - | proves startup + vectors + linker |

## M1 — Core and clock
| Item | Status | Notes |
|---|---|---|
| `reg.h` | SW | |
| `scb_regs.h`, `nvic_regs.h`, `systick_regs.h` | SW | |
| SCB | SW | |
| NVIC (`nvic.c`) | SW | |
| IRQ dispatch (`irq.c`) | SW | |
| SysTick | SW | |
| Critical section | - | deferred: needed before data is shared between ISR and main code, at the latest for M3 |
| `bsp_assert_fail()` | SW | `CONFIG_ASSERT` on |
| RCC (reference peripheral) | SW | regs, API, driver written; not run on hardware |
| FLASH: read access (latency, prefetch) | SW | registers all declared and checked against PM0075 |
| FLASH: program/erase API | - | registers declared; API written when parameter storage starts (M5) |
| Clock 72 MHz (`clock.c`) | SW | build-time dividers with `#error` checks; sequence and getters checked in a host simulation |

## M2 — I/O and debug output
| Item | Status | Notes |
|---|---|---|
| GPIO | SW | regs, API, driver; checked in a host simulation (write order, nibbles, asserts). Multi-instance shape recorded in ARCHITECTURE §7 |
| AFIO (`afio_init()` writes AFIO_MAPR once; `afio_set_exti()`) | SW | config matrix (valid MAPR values, #error cases) and EXTICR host simulation checked |
| `chip/pinmap.h` (pin cfgsets per peripheral, selected by the same `AFIO_*` values) | SW | 77 signals checked against an independent RM0008 table for 10 remap configs, and through `gpio_config()`; I2C SMBA pins left to the I2C driver decision |
| EXTI | SW | lines 0..15, interrupt only (no EMR); `exti.c` owns the 7 vectors and calls one callback per line; edges come from the GPIO `cfgset`. Builds with and without `CONFIG_ASSERT`; dispatch, attach/detach order, single-bit PR clears, port-conflict assert, the `gpio_config()` edge bits and the line release in `gpio_deinit()` checked in a host simulation. First board test: `exti_set_pending()` (SWIER) needs no external circuit |
| DBGMCU | - | |
| USART1 (polling) + minimal printf | WIP | driver `SW`: USART1..3 (CODING_STANDARD §8.4), async, parity, 1/2 stop bits, polling; BRR, register order, pin order, error flags and timeouts checked in a host simulation. Interrupts and DMA in M4. printf: not started |

## M3 — uC/OS-II port
| Item | Status | Notes |
|---|---|---|
| Kernel source imported | - | |
| Port: PendSV, tick, hooks | - | |
| Two tasks blinking at different rates | - | |

## M4 — Peripherals for the robot
| Item | Status | Notes |
|---|---|---|
| DMA1 | - | |
| TIM1, TIM2/3/4 (PWM, encoder, input capture) | - | |
| I2C1/2 | - | check ES096 errata; bus recovery reconfigures SCL at runtime: revisit the no-critical-section rule of `gpio_config()` (CODING_STANDARD §8.1) |
| ADC1/2 | - | battery voltage |
| USART2/3 | - | polling driver exists (M2); add interrupt + ring buffer and DMA |

## M5 — Balance robot application
| Item | Status | Notes |
|---|---|---|
| Board pin map | - | needs hardware info |
| IMU driver | - | |
| Motor + encoder drivers | - | |
| Filter + PID | - | |
| Tasks and tuning | - | |

## M6 — Remaining peripherals
SPI1/2, IWDG, WWDG, CRC, CAN, USB.

Out of scope (CODING_STANDARD §1): PWR and low-power modes, RTC, BKP, LSE, CSS, MCO.
