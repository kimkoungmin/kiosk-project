/*
 * ttg_view.h - 화면 그리기 (Task_Display 전용, 순수 C)
 *  GLCD 128x64 : 8페이지 x 128열, 1바이트 = 세로 8픽셀(LSB가 위)
 *               -> 수업 드라이버의 screen[8][128] / Axis_xy() 구조와 같다.
 *  문자 LCD 16x2 : 영문 + 진행 막대용 사용자 문자 2개
 */
#ifndef TTG_VIEW_H
#define TTG_VIEW_H

#include <stdint.h>
#include "ttg_core.h"
#include "ttg_ui.h"

#define TTG_GLCD_W      128u
#define TTG_GLCD_H      64u
#define TTG_GLCD_PAGES  8u

/* 문자 LCD 진행 막대 문자 (HD44780 CGRAM 1번, 2번) */
#define TTG_LCD_CELL_FULL   0x01
#define TTG_LCD_CELL_EMPTY  0x02
extern const uint8_t ttg_lcd_cgram[2][8];   /* CGRAM 1, 2번에 넣을 모양 */

/* GLCD 그리기에 필요한 값 (Task_Display가 뮤텍스 안에서 복사해 온다) */
typedef struct {
    TTG_UI   ui;
    uint32_t receive_ms[TTG_MENU_COUNT];   /* 6개 메뉴 예상 수령시간 */
    uint8_t  closed;                        /* 10건 접수 완료         */
} TTG_GlcdIn;

void ttg_view_glcd(const TTG_GlcdIn *in, uint8_t fb[TTG_GLCD_PAGES][TTG_GLCD_W]);

/* 문자 LCD 두 줄 (각 16자 + NUL). alert_no != 0 이면 완료 알림 화면 */
void ttg_view_lcd(const TTG_Store *s, uint32_t now_v, uint8_t alert_no,
                  char line1[17], char line2[17]);

/* 메뉴 영문 이름 (문자 LCD, UART용, 12자 이내) */
const char *ttg_menu_en(uint8_t menu);
const char *ttg_variant_en(uint8_t menu, uint8_t variant);

/* 텍스트 폭(픽셀) - 테스트용으로 공개 */
unsigned ttg_text_width(const char *s, unsigned scale);

#endif
