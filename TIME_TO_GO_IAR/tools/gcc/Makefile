# GCC 검증 빌드 (IAR 없이 같은 소스가 Cortex-M3로 빌드되는지 확인, firmware/*.hex 생성)
# 사용: make -C tools/gcc   (arm-none-eabi-gcc가 PATH에 있어야 함, 또는 CROSS=경로/arm-none-eabi-)
CROSS  ?= arm-none-eabi-
ROOT   := ../..
OUT    := $(ROOT)/build
CFLAGS := -mcpu=cortex-m3 -mthumb -Os -g -std=gnu99 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
          -I$(ROOT)/app -I$(ROOT)/bsp -I$(ROOT)/ucos/Source -I$(ROOT)/ucos/Cfg -I$(ROOT)/ucos/Port/GNU
KERNEL := os_core os_flag os_mbox os_mem os_mutex os_q os_sem os_task os_time os_tmr
SRC    := $(wildcard $(ROOT)/app/*.c) $(ROOT)/bsp/bsp.c $(ROOT)/bsp/glcd.c $(ROOT)/bsp/clcd.c $(ROOT)/bsp/comm.c \
          startup_gcc.c $(addprefix $(ROOT)/ucos/Source/,$(addsuffix .c,$(KERNEL))) \
          $(ROOT)/ucos/Port/os_cpu_c.c $(ROOT)/ucos/Port/GNU/os_cpu_a.S

all:
	@mkdir -p $(OUT)
	$(CROSS)gcc $(CFLAGS) $(SRC) -T stm32f103ve.ld -nostartfiles --specs=nano.specs --specs=nosys.specs \
	    -Wl,--gc-sections,-Map=$(OUT)/TIME_TO_GO.map -o $(OUT)/TIME_TO_GO.elf
	$(CROSS)objcopy -O ihex $(OUT)/TIME_TO_GO.elf $(ROOT)/firmware/TIME_TO_GO.hex
	$(CROSS)objcopy -O binary $(OUT)/TIME_TO_GO.elf $(ROOT)/firmware/TIME_TO_GO.bin
	$(CROSS)size $(OUT)/TIME_TO_GO.elf
