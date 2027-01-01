TOOLROOT := D:/STM32CubeIDE_1.8.0/STM32CubeIDE/plugins
GCCDIR := $(TOOLROOT)/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.12.3.rel1.win32_1.0.200.202406191623/tools/bin
SHELL := cmd.exe
.SHELLFLAGS := /c

CC := $(GCCDIR)/arm-none-eabi-gcc.exe
SIZE := $(GCCDIR)/arm-none-eabi-size.exe
OBJCOPY := $(GCCDIR)/arm-none-eabi-objcopy.exe

PROJECT := FallGuard_H743
SOURCES := $(wildcard Core/Src/*.c) $(wildcard Core/Src/HAL/*.c) $(wildcard Core/Startup/*.c)
OBJECTS := $(patsubst %.c,build/%.o,$(SOURCES))

INCLUDES := -ICore/Inc -IDrivers/STM32H7xx_HAL_Driver/Inc \
            -IDrivers/STM32H7xx_HAL_Driver/Inc/Legacy \
            -IDrivers/CMSIS/Device/ST/STM32H7xx/Include -IDrivers/CMSIS/Include
COMMON := -mcpu=cortex-m7 -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb \
          -DSTM32H743xx -DUSE_HAL_DRIVER -ffunction-sections -fdata-sections
CFLAGS := $(COMMON) $(INCLUDES) -std=gnu11 -Og -g3 -Wall -Wextra
LDFLAGS := $(COMMON) -TSTM32H743IITX_FLASH.ld -Wl,--gc-sections \
           -Wl,-Map=build/$(PROJECT).map -specs=nano.specs -specs=nosys.specs -lm

.PHONY: all clean
all: build/$(PROJECT).elf build/$(PROJECT).hex

build/$(PROJECT).elf: $(OBJECTS) STM32H743IITX_FLASH.ld
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

build/$(PROJECT).hex: build/$(PROJECT).elf
	$(OBJCOPY) -O ihex $< $@

build/%.o: %.c
	if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	@echo Remove the build directory from this project to clean.

-include $(OBJECTS:.o=.d)
