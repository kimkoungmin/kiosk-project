# PC에서 돌리는 검사용 Makefile (보드 빌드는 IAR 수업 프로젝트에서 한다)
CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion -Isrc
LOGIC   = src/ttg_core.c src/ttg_ui.c src/ttg_view.c src/ttg_font.c

.PHONY: all test preview check font clean
all: test check preview

test:                       ## 기획안 숫자·흐름 자동 테스트
	@mkdir -p build
	$(CC) $(CFLAGS) -fsanitize=address,undefined -g $(LOGIC) test/test_core.c -o build/test_core
	./build/test_core

check:                      ## RTOS 응용 파일 문법·타입 검사 (가짜 includes.h 사용)
	$(CC) $(CFLAGS) -pedantic -fsyntax-only -Itest/stub src/app_TimeToGo.c
	$(CC) $(CFLAGS) -pedantic -fsyntax-only -Itest/stub -DTTG_UART_USE_COMMRTOS=0 src/app_TimeToGo.c
	@echo "app_TimeToGo.c syntax OK"

preview:                    ## GLCD 화면 미리보기 PNG (Python Pillow 필요)
	@mkdir -p build/prev
	$(CC) $(CFLAGS) $(LOGIC) test/preview.c -o build/preview
	rm -f build/prev/*.pbm
	./build/preview build/prev
	python3 tools/pbm_sheet.py build/prev docs/glcd_preview.png

font:                       ## 화면 문구를 바꾼 뒤 글꼴·문구 파일 다시 만들기
	python3 tools/gen_font.py

clean:
	rm -rf build
