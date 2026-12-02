# Load board configuration
CONFIG_FILE ?= board.config

ifneq ($(wildcard $(CONFIG_FILE)),)
    include $(CONFIG_FILE)
else
    $(error Configuration file '$(CONFIG_FILE)' not found!)
endif

# Resolve directory containing this Makefile
MAKEFILE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

# Locate ASR RTOS SDK directory (priority: board.config -> repo ../../sdk -> Arduino libraries)
ifneq ($(strip $(sdk_dir)),)
    SDK_DIR := $(sdk_dir)
else ifneq ($(wildcard $(MAKEFILE_DIR)../../sdk/asr_std.h),)
    SDK_DIR := $(abspath $(MAKEFILE_DIR)../../sdk)
else ifneq ($(wildcard $(HOME)/Documents/Arduino/libraries/ASR_RTOS/sdk/asr_std.h),)
    SDK_DIR := $(HOME)/Documents/Arduino/libraries/ASR_RTOS/sdk
else ifneq ($(wildcard $(USERPROFILE)/Documents/Arduino/libraries/ASR_RTOS/sdk/asr_std.h),)
    SDK_DIR := $(USERPROFILE)/Documents/Arduino/libraries/ASR_RTOS/sdk
else
    $(error Could not locate ASR_RTOS sdk/ directory. Set 'sdk_dir=/path/to/sdk' in $(CONFIG_FILE))
endif

# Toolchain definitions
CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
OBJDUMP = arm-none-eabi-objdump
SIZE    = arm-none-eabi-size
XXD     = xxd

# Source files
SRC      ?= ../program.c
LD_SCRIPT = program.ld
SDK_SRCS := $(wildcard $(SDK_DIR)/*.c)
SDK_OBJS := $(patsubst $(SDK_DIR)/%.c, sdk_%.o, $(SDK_SRCS))

# Default terminal_buffer to 0 if not set in config
terminal_buffer ?= 0

# Set architecture-specific compiler and linker flags
ifeq ($(core),m7)
    CPU_FLAGS   = -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16
    OPT_FLAGS   = -O2 -ffreestanding -fno-builtin -fPIC -ffunction-sections -fdata-sections
    LDFLAGS     = -nostdlib -Wl,-T,$(LD_SCRIPT) -Wl,--gc-sections
    LDLIBS      =
else ifeq ($(core),m0plus)
    CPU_FLAGS   = -mcpu=cortex-m0plus -mthumb -mfloat-abi=soft
    OPT_FLAGS   = -Os -ffreestanding -fno-builtin -fPIE -ffunction-sections -fdata-sections
    LDFLAGS     = -nostdlib -nostartfiles -Wl,-T,$(LD_SCRIPT) -Wl,--gc-sections -Wl,-e,program_entry
    LDLIBS      = -lgcc
else ifeq ($(core),m33)
    CPU_FLAGS   = -mcpu=cortex-m33 -mthumb -mfloat-abi=soft
    OPT_FLAGS   = -Os -ffreestanding -fno-builtin -fPIE -mpic-data-is-text-relative -ffunction-sections -fdata-sections
    LDFLAGS     = -nostdlib -nostartfiles -Wl,-T,$(LD_SCRIPT) -Wl,--gc-sections -Wl,-e,program_entry
    LDLIBS      = -lgcc
else
    $(error Invalid core specified in $(CONFIG_FILE): '$(core)'. Allowed values: core=m7, core=m0plus, core=m33)
endif

INCLUDES = -I"$(SDK_DIR)"
CFLAGS   = $(CPU_FLAGS) $(OPT_FLAGS) $(INCLUDES)

# Targets
ALL_TARGETS = program.S program.o $(SDK_OBJS) program.elf program.bin program_bin.cpp

.PHONY: all clean print_buffer

all: $(ALL_TARGETS) print_buffer
	@echo "Build complete for target core: $(core) (SDK: $(SDK_DIR))"

# 1. Generate Assembly Output (.S)
program.S: $(SRC)
	$(CC) $(CFLAGS) -S $< -o $@

# 2. Generate Object Files (.o)
program.o: $(SRC)
	$(CC) $(CFLAGS) -c $< -o $@

sdk_%.o: $(SDK_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# 3. Link into ELF (.elf)
program.elf: program.o $(SDK_OBJS) $(LD_SCRIPT)
	$(CC) $(CPU_FLAGS) $(LDFLAGS) program.o $(SDK_OBJS) $(LDLIBS) -o $@

# 4. Generate Raw Executable Binary (.bin)
program.bin: program.elf
	$(OBJCOPY) -O binary $< $@

# 5. Generate C++ array representation using xxd -i (.cpp)
program_bin.cpp: program.bin
	@echo "// Generated from program.bin via xxd -i" > $@
	@echo "#include <cstddef>" >> $@
	@echo "" >> $@
	$(XXD) -i $< >> $@

# Optional step: print buffer and size to terminal if terminal_buffer=1
print_buffer: program.bin
ifeq ($(terminal_buffer),1)
	@echo "========================================================================="
	@echo "C++ Buffer Output (terminal_buffer=1):"
	@echo "========================================================================="
	@$(SIZE) program.elf
	@echo "========================================================================="
	@$(XXD) -i program.bin
	@echo "========================================================================="
endif

clean:
	rm -f $(ALL_TARGETS)
