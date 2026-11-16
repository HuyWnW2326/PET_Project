# STM32F103C8T6 bare-metal BSP → uC/OS-II → self-balancing robot

The user writes in Vietnamese; reply in Vietnamese. Everything written into the repo is English.

## Read before working
- `docs/ARCHITECTURE.md` — layers, directory layout, boot, interrupt flow, RTOS hooks
- `docs/CODING_STANDARD.md` — naming, register access, types, errors, formatting
- `docs/ROADMAP.md` — current milestone and status of each item

If a rule is missing or must change: propose it, update the document first, then the code.

## Hard rules
- No CMSIS/HAL/LL. Registers come from RM0008 / PM0056 only, with exact RM0008 names.
- First line of every `.c/.h/.ld` file is its path comment, then one blank line.
- Comments: minimal, no manual/section references in code, section headers are just the name (`/* SPI1 */`).
- Registers are touched only through `reg_*` helpers in `"arch/reg.h"`.
- Includes are namespaced (`"arch/nvic.h"`, `"chip/irq.h"`, `"lib/err.h"`); never `#include` `config.h` (it is force-included).
- New peripherals copy the shape of the reference peripheral (ARCHITECTURE.md §7).
- Do not add directories or files the roadmap has not reached yet.

## Before saying "done"
1. `make` builds clean (`-Werror`).
2. `clang-format --dry-run --Werror` on changed files prints nothing.
3. New `.c` files are listed in the `Makefile`.
4. `docs/ROADMAP.md` status updated.
