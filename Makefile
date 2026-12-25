# ==============================================================================
# Makefile — TM4C123G Real-Time Telemetry & LCD Diagnostic Deck
# Target MCU: TI TM4C123GH6PM (ARM Cortex-M4F, 256 KB Flash, 32 KB SRAM)
# Toolchain:  Arm GNU Toolchain (arm-none-eabi-gcc / arm-none-eabi-g++)
# ==============================================================================

# Project output name and directory layout
PROJECT   := telemetry_deck
BUILD_DIR := build
SRC_DIR   := src
INC_DIR   := inc
LD_SCRIPT := tm4c123gh6pm.ld

# Cross-compiler and binary utilities
CC      := arm-none-eabi-gcc
CXX     := arm-none-eabi-g++
OBJCOPY := arm-none-eabi-objcopy
OBJDUMP := arm-none-eabi-objdump
SIZE    := arm-none-eabi-size
FLASHER := lm4flash

# Automatic discovery of all C and C++ source files in src/
C_SRCS   := $(wildcard $(SRC_DIR)/*.c)
CXX_SRCS := $(wildcard $(SRC_DIR)/*.cpp)

# Map source files to object files inside build/
OBJS := $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(C_SRCS))
OBJS += $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(CXX_SRCS))

# Dependency files generated automatically by -MMD -MP
DEPS := $(OBJS:.o=.d)

# Cortex-M4F architecture and hardware floating-point unit (FPU) flags
MCU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

# Target device macros (used by TivaWare / CMSIS headers)
DEFS := -DPART_TM4C123GH6PM -DTARGET_IS_TM4C123_RB1

# Include paths
INCLUDES := -I$(INC_DIR)

# Common compiler flags (optimization, warnings, section splitting for dead-code removal)
COMMON_FLAGS := $(MCU_FLAGS) $(DEFS) $(INCLUDES) -Og -g3 -Wall -Wextra \
                -ffunction-sections -fdata-sections -MMD -MP

# C-specific and C++-specific flags (no exceptions/RTTI for lean bare-metal footprint)
CFLAGS   := $(COMMON_FLAGS) -std=c11
CXXFLAGS := $(COMMON_FLAGS) -std=c++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics

# Linker flags (newlib-nano, garbage-collect unused sections, generate memory map)
LDFLAGS := $(MCU_FLAGS) -T$(LD_SCRIPT) --specs=nano.specs --specs=nosys.specs \
           -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map

# Default target: build ELF, raw BIN for flashing, HEX, and disassembly listing
.PHONY: all
all: $(BUILD_DIR)/$(PROJECT).bin $(BUILD_DIR)/$(PROJECT).hex $(BUILD_DIR)/$(PROJECT).lst size

# Link object files into final ELF executable
$(BUILD_DIR)/$(PROJECT).elf: $(OBJS) $(LD_SCRIPT)
@mkdir -p $(BUILD_DIR)
$(CXX) $(OBJS) $(LDFLAGS) -o $@

# Convert ELF to raw binary image for lm4flash / LM Flash Programmer
$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
$(OBJCOPY) -O binary $< $@

# Convert ELF to Intel HEX format
$(BUILD_DIR)/$(PROJECT).hex: $(BUILD_DIR)/$(PROJECT).elf
$(OBJCOPY) -O ihex $< $@

# Generate interleaved assembly listing for cycle and register inspection
$(BUILD_DIR)/$(PROJECT).lst: $(BUILD_DIR)/$(PROJECT).elf
$(OBJDUMP) -h -S $< > $@

# Compile C source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
@mkdir -p $(BUILD_DIR)
$(CC) $(CFLAGS) -c $< -o $@

# Compile C++ source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
@mkdir -p $(BUILD_DIR)
$(CXX) $(CXXFLAGS) -c $< -o $@

# Print Flash (.text/.rodata) and SRAM (.data/.bss) usage summary
.PHONY: size
size: $(BUILD_DIR)/$(PROJECT).elf
$(SIZE) --format=berkeley $<

# Flash compiled binary onto the TM4C123G LaunchPad over ICDI USB
.PHONY: flash
flash: $(BUILD_DIR)/$(PROJECT).bin
$(FLASHER) $<

# Remove all build artifacts
.PHONY: clean
clean:
rm -rf $(BUILD_DIR)

# Include auto-generated header dependency rules
-include $(DEPS)