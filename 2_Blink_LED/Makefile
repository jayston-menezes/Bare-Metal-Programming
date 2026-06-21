# ============================================================================
# Compiler flags
# ============================================================================

# Enable warnings
# Extra safety warnings
# Generate debug information
# No optimization for debugging
# Put each function/data into separate sections
# Configure Cortex-M4 + FPU

CFLAGS ?= \
	-W \
	-Wall \
	-Wextra \
	-Werror \
	-Wundef \
	-Wshadow \
	-Wdouble-promotion \
	-Wformat-truncation \
	-fno-common \
	-Wconversion \
	-g3 \
	-O0 \
	-ffunction-sections \
	-fdata-sections \
	-I. \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfloat-abi=hard \
	-mfpu=fpv4-sp-d16 \
	$(EXTRA_CFLAGS)

# ============================================================================
# Linker flags
# ============================================================================

# Use custom linker script
# Disable default startup/runtime files
# Use smaller nano libc
# Remove unused sections
# Generate memory map file

LDFLAGS ?= \
	-Th753.ld \
	-nostartfiles \
	-nostdlib \
	--specs=nano.specs \
	-lc \
	-lgcc \
	-Wl,--gc-sections \
	-Wl,-Map=$@.map

# ============================================================================
# Source files
# ============================================================================

SOURCES = main.c

# ============================================================================
# Default target
# ============================================================================

all: firmware.bin

# ============================================================================
# Build ELF firmware
# ============================================================================

firmware.elf: $(SOURCES)
	arm-none-eabi-gcc $(SOURCES) $(CFLAGS) $(LDFLAGS) -o $@

# ============================================================================
# Convert ELF -> raw binary
# ============================================================================

firmware.bin: firmware.elf
	arm-none-eabi-objcopy -O binary $< $@

# ============================================================================
# Flash firmware using ST-Link
# ============================================================================

flash: firmware.bin
	st-flash --reset write $< 0x08000000

# ============================================================================
# Clean build files
# ============================================================================

clean:
	rm -rf firmware.*

# ============================================================================
# Phony targets
# ============================================================================

.PHONY: all clean flash