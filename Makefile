CROSS ?= arm-none-eabi-
CC = $(CROSS)gcc
OBJCOPY = $(CROSS)objcopy
SIZE = $(CROSS)size
INCLUDES = -Isrc -Iplatform -Iconfig -Ivendor/ucos2 -Ivendor/port
CFLAGS = -mcpu=cortex-m3 -mthumb -mfloat-abi=soft -std=gnu99 -Os -g3 -ffunction-sections -fdata-sections -Wall -Wextra $(INCLUDES) -MMD -MP
KERNEL = os_core os_task os_time os_mutex os_sem os_flag os_mbox os_mem os_q os_tmr
SRC = src/main.c src/ttg_core.c src/ttg_ui.c src/ttg_graphics.c platform/startup.c platform/stm32f103.c platform/displays.c vendor/port/os_cpu_c.c $(addprefix vendor/ucos2/,$(addsuffix .c,$(KERNEL)))
OBJ = $(addprefix build/,$(SRC:.c=.o)) build/vendor/port/os_cpu_a.o
.PHONY: all clean test
all: board
serial: build/time_to_go_serial.hex build/time_to_go_serial.bin
build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
build/vendor/port/os_cpu_a.o: vendor/port/os_cpu_a.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
build/time_to_go_serial.elf: $(OBJ) platform/stm32f103ve.ld
	$(CC) $(CFLAGS) $(OBJ) -Tplatform/stm32f103ve.ld -nostartfiles --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections,-Map=build/time_to_go_serial.map -o $@
	$(SIZE) $@
build/%.hex: build/%.elf
	$(OBJCOPY) -O ihex $< $@
build/%.bin: build/%.elf
	$(OBJCOPY) -O binary $< $@
test:
	@mkdir -p build
	gcc -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -g -Isrc src/ttg_core.c src/ttg_ui.c src/ttg_graphics.c tests/test_app.c -o build/test_app
	./build/test_app
clean:
	rm -rf build

-include $(OBJ:.o=.d)

.PHONY: course test-keys test-connection
course: board
test-keys test-connection:
	@mkdir -p build
	gcc -std=c99 -Wall -Wextra -Werror -Icourse -Isrc course/course_input.c src/ttg_core.c src/ttg_ui.c tests/test_course_input.c -o build/test_course_input
	./build/test_course_input
.PHONY: test-scanner
test-scanner:
	@mkdir -p build
	gcc -std=c99 -Wall -Wextra -Werror -Icourse tests/test_press_only.c -o build/test_press_only
	./build/test_press_only

.PHONY: board
board:
	@mkdir -p build
	$(CC) $(CFLAGS) -Iboard src/main.c src/ttg_core.c src/ttg_ui.c src/ttg_graphics.c board/board.c board/PE12864_drv_5x7eng.c board/I2C_LCD_drv.c platform/startup.c vendor/port/os_cpu_c.c vendor/port/os_cpu_a.S $(addprefix vendor/ucos2/,$(addsuffix .c,$(KERNEL))) -Tplatform/stm32f103ve.ld -nostartfiles --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections,-Map=build/time_to_go_board.map -o build/time_to_go_board.elf
	$(OBJCOPY) -O ihex build/time_to_go_board.elf build/time_to_go_board.hex
	$(OBJCOPY) -O binary build/time_to_go_board.elf build/time_to_go_board.bin
	$(SIZE) build/time_to_go_board.elf

.PHONY: test-board
test-board:
	gcc -std=c99 -Wall -Wextra -Werror -Wno-unused-function -Iboard tests/test_board_mapping.c -o build/test_board_mapping
	./build/test_board_mapping
