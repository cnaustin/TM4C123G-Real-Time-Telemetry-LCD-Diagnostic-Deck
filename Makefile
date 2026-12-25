PROJECT   := telemetry_deck
BUILD_DIR := build
SRC_DIR   := src
INC_DIR   := inc
LD_SCRIPT := tm4c123gh6pm.ld

CC      := arm-none-eabi-gcc
CXX     := arm-none-eabi-g++
OBJCOPY := arm-none-eabi-objcopy
OBJDUMP := arm-none-eabi-objdump
SIZE    := arm-none-eabi-size
FLASHER := lm4flash

C_SRCS   := $(wildcard $(SRC_DIR)/*.c)
CXX_SRCS := $(wildcard $(SRC_DIR)/*.cpp)
OBJS     := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(C_SRCS)) $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(CXX_SRCS))
DEPS     := $(OBJS:.o=.d)

MCU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS      := -DPART_TM4C123GH6PM -DTARGET_IS_TM4C123_RB1
INCLUDES  := -I$(INC_DIR)

COMMON_FLAGS := $(MCU_FLAGS) $(DEFS) $(INCLUDES) -Og -g3 -Wall -Wextra -ffunction-sections -fdata-sections -MMD -MP
CFLAGS       := $(COMMON_FLAGS) -std=c11
CXXFLAGS     := $(COMMON_FLAGS) -std=c++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS      := $(MCU_FLAGS) -T$(LD_SCRIPT) --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map

.PHONY: all size flash clean

all: $(BUILD_DIR)/$(PROJECT).bin $(BUILD_DIR)/$(PROJECT).hex $(BUILD_DIR)/$(PROJECT).lst size

$(BUILD_DIR)/$(PROJECT).elf: $(OBJS) $(LD_SCRIPT)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/$(PROJECT).hex: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/$(PROJECT).lst: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJDUMP) -h -S $< > $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

size: $(BUILD_DIR)/$(PROJECT).elf
	$(SIZE) --format=berkeley $<

flash: $(BUILD_DIR)/$(PROJECT).elf
	openocd -f board/ti_ek-tm4c123gxl.cfg -c "reset_config none; init; halt; flash write_image erase build/telemetry_deck.elf; verify_image build/telemetry_deck.elf; resume; exit"

clean:
	@rm -rf $(BUILD_DIR)

-include $(DEPS)
