# Makefile - STM32F103C8T6 BSP (Cortex-M3, bare metal)
#
# Builds the application named by APP (app/$(APP)/) with the BSP into
# build/$(APP).elf, .bin and .map. Flashing is not handled yet.

# ---------------------------------------------------------------------------
# Tools
# ---------------------------------------------------------------------------

CROSS   ?= arm-none-eabi-
CC       = $(CROSS)gcc
OBJCOPY  = $(CROSS)objcopy
OBJDUMP  = $(CROSS)objdump
SIZE     = $(CROSS)size

# ---------------------------------------------------------------------------
# Directories
# ---------------------------------------------------------------------------

BUILD_DIR = build

ARCH_DIR = arch/arm/cortex-m3
CHIP_DIR = chip/stm32f103

APP ?= blinky

# Headers are included with their namespace: "arch/nvic.h", "chip/irq.h", "lib/err.h".
INCLUDES = -I$(ARCH_DIR)/include \
           -I$(CHIP_DIR)/include \
           -Ilib/include

# config.h is force-included into every file, so no file can forget it.
CONFIG_H = config/config.h

# ---------------------------------------------------------------------------
# Flags
# ---------------------------------------------------------------------------

ARCH_FLAGS = -mcpu=cortex-m3 -mthumb
OPT_FLAGS  = -Og -g3
WARN_FLAGS = -Wall -Wextra -Wundef -Werror

CFLAGS  = $(ARCH_FLAGS) $(OPT_FLAGS) $(WARN_FLAGS)
CFLAGS += -std=gnu11
CFLAGS += -ffreestanding -fno-common
CFLAGS += -ffunction-sections -fdata-sections
CFLAGS += -MMD -MP
CFLAGS += -include $(CONFIG_H)

LDSCRIPT = $(CHIP_DIR)/ld/stm32f103c8.ld

# No C library: the BSP brings its own startup; libgcc supplies the division helpers.
LDFLAGS  = $(ARCH_FLAGS) -nostdlib -T $(LDSCRIPT)
LDFLAGS += -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(APP).map -Wl,--print-memory-usage
LDLIBS   = -lgcc

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------

ARCH_SRCS = $(ARCH_DIR)/src/critical.c \
            $(ARCH_DIR)/src/irq.c \
            $(ARCH_DIR)/src/nvic.c \
            $(ARCH_DIR)/src/scb.c \
            $(ARCH_DIR)/src/systick.c

CHIP_SRCS = $(CHIP_DIR)/src/startup.c \
            $(CHIP_DIR)/src/vectors.c \
            $(CHIP_DIR)/src/rcc.c \
            $(CHIP_DIR)/src/clock.c \
            $(CHIP_DIR)/src/flash.c \
            $(CHIP_DIR)/src/gpio.c \
            $(CHIP_DIR)/src/afio.c \
            $(CHIP_DIR)/src/exti.c \
            $(CHIP_DIR)/src/usart.c \
            $(CHIP_DIR)/src/tim.c \
            $(CHIP_DIR)/src/i2c.c \
            $(CHIP_DIR)/src/dma.c

LIB_SRCS = lib/src/err.c

APP_SRCS_blinky = app/blinky/main.c

APP_SRCS = $(APP_SRCS_$(APP))
ifeq ($(APP_SRCS),)
$(error unknown APP '$(APP)')
endif

SRCS = $(ARCH_SRCS) $(CHIP_SRCS) $(LIB_SRCS) $(APP_SRCS)
OBJS = $(SRCS:%.c=$(BUILD_DIR)/%.o)
DEPS = $(OBJS:.o=.d)

ELF = $(BUILD_DIR)/$(APP).elf
BIN = $(BUILD_DIR)/$(APP).bin

# ---------------------------------------------------------------------------
# Rules
# ---------------------------------------------------------------------------

.PHONY: all clean

all: $(BIN)
	$(SIZE) $(ELF)

$(ELF): $(OBJS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)