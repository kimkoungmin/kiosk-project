/*
 * ttg_ui.h - 고객 주문 화면 단계 (Task_Order 전용, 순수 C)
 * 최종 기획안 4, 9, 10절 구현. 시간 값은 "현실 ms"(결과 화면 3초)만 다룬다.
 */
#ifndef TTG_UI_H
#define TTG_UI_H

#include <stdint.h>
#include "ttg_core.h"

#define TTG_RESULT_MS   3000u     /* 주문번호·NO AVAILABLE MENU 표시: 현실 3초 */

enum { UI_HOME = 0, UI_TIME, UI_MENU, UI_TYPE, UI_CONFIRM, UI_RESULT };
enum { RES_NONE = 0, RES_ORDER, RES_NO_MENU, RES_CLOSED };

/* ttg_ui_key()가 Task_Order에게 돌려주는 요청 */
enum { UI_ACT_NONE = 0, UI_ACT_REDRAW, UI_ACT_CONFIRM };

typedef struct {
    uint8_t  screen;       /* UI_HOME ...                               */
    uint8_t  timed;        /* 1 = 시간제한 주문                         */
    uint8_t  minutes;      /* 대기 가능시간 설정값 0~30                 */
    uint8_t  page;         /* 0 = COFFEE, 1 = NON-COFFEE                */
    uint8_t  menu;         /* 선택한 메뉴 0~5                           */
    uint8_t  variant;      /* 선택한 세부 종류 0/1                      */
    uint8_t  result;       /* RES_*                                     */
    uint8_t  result_no;    /* 발급한 주문번호                           */
    uint32_t result_until; /* 결과 화면 종료 시각 (현실 ms)             */
} TTG_UI;

void    ttg_ui_init(TTG_UI *u);

/*
 * 버튼 하나 처리.
 *  receive_ms : 지금 6개 메뉴의 예상 수령시간 (Task_Estimator 결과)
 *  closed     : 10건 접수가 끝났으면 1
 *  now_real   : 현실 ms
 * 현재 화면에서 쓰지 않는 버튼은 무시한다.
 */
uint8_t ttg_ui_key(TTG_UI *u, uint8_t key, const uint32_t receive_ms[TTG_MENU_COUNT],
                   uint8_t closed, uint32_t now_real);

/* 최종 ENTER 판정 결과 반영 (Task_Scheduler 응답) */
void    ttg_ui_confirm_result(TTG_UI *u, int reg_result, uint8_t order_no,
                              uint8_t any_menu_ok, uint32_t now_real);

/* 결과 화면 3초가 지나면 초기 화면으로. 화면이 바뀌면 1 */
int     ttg_ui_tick(TTG_UI *u, uint32_t now_real);

/* 시간제한 주문이면 대기 가능시간 안에 받을 수 있는지, 일반 주문이면 항상 1 */
int     ttg_ui_menu_selectable(const TTG_UI *u, uint8_t menu,
                               const uint32_t receive_ms[TTG_MENU_COUNT]);

#endif
