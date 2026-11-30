/*
 * ttg_ui.c - 고객 주문 화면 단계
 *
 *  HOME --S19--> MENU --S3~S5--> TYPE --S15/S16--> CONFIRM --S6--> (Scheduler 판정) --> RESULT --3초--> HOME
 *  HOME --S20--> TIME --S6(1~30분)--> MENU ...
 */
#include "ttg_ui.h"
#include <string.h>

static void show_result(TTG_UI *u, uint8_t kind, uint8_t no, uint32_t now_real)
{
    u->screen       = UI_RESULT;
    u->result       = kind;
    u->result_no    = no;
    u->result_until = now_real + TTG_RESULT_MS;
}

static void go_home(TTG_UI *u)
{
    u->screen = UI_HOME;
    u->result = RES_NONE;
}

void ttg_ui_init(TTG_UI *u)
{
    memset(u, 0, sizeof(*u));
    u->screen = UI_HOME;
}

int ttg_ui_menu_selectable(const TTG_UI *u, uint8_t menu, const uint32_t receive_ms[TTG_MENU_COUNT])
{
    if (menu >= TTG_MENU_COUNT) return 0;
    if (!u->timed) return 1;
    return ttg_menu_ok(receive_ms[menu], u->minutes);
}

uint8_t ttg_ui_key(TTG_UI *u, uint8_t key, const uint32_t receive_ms[TTG_MENU_COUNT],
                   uint8_t closed, uint32_t now_real)
{
    switch (u->screen) {

    case UI_HOME:                                   /* 주문 방식 선택 */
        if (key != 19u && key != 20u) return UI_ACT_NONE;
        if (closed) return UI_ACT_NONE;             /* 010번까지 접수 후 추가 주문 없음 */
        u->timed   = (key == 20u) ? 1u : 0u;
        u->minutes = 0u;                            /* 매번 0분에서 시작 */
        u->page    = 0u;
        u->screen  = u->timed ? UI_TIME : UI_MENU;
        return UI_ACT_REDRAW;

    case UI_TIME:                                   /* 대기 가능시간 설정 */
        if (key >= 11u && key <= 14u) {             /* S11~S14 = 5/10/15/20분 */
            u->minutes = (uint8_t)((key - 10u) * 5u);
            return UI_ACT_REDRAW;
        }
        if (key == 9u) {                            /* +1분, 최대 30 */
            if (u->minutes < TTG_MAX_MINUTES) { u->minutes++; return UI_ACT_REDRAW; }
            return UI_ACT_NONE;
        }
        if (key == 10u) {                           /* -1분, 최소 0 */
            if (u->minutes > 0u) { u->minutes--; return UI_ACT_REDRAW; }
            return UI_ACT_NONE;
        }
        if (key == 6u) {
            if (u->minutes < TTG_MIN_MINUTES) return UI_ACT_NONE;   /* 0분 ENTER: 화면 유지 */
            if (!ttg_any_menu_ok(receive_ms, u->minutes)) {        /* 6종 모두 불가 */
                show_result(u, RES_NO_MENU, 0u, now_real);
                return UI_ACT_REDRAW;
            }
            u->page   = 0u;
            u->screen = UI_MENU;
            return UI_ACT_REDRAW;
        }
        return UI_ACT_NONE;

    case UI_MENU:                                   /* 메뉴 선택 (2페이지) */
        if (key == 17u) {                           /* 첫 페이지에서는 유지 */
            if (u->page > 0u) { u->page--; return UI_ACT_REDRAW; }
            return UI_ACT_NONE;
        }
        if (key == 18u) {                           /* 마지막 페이지에서는 유지 */
            if (u->page < 1u) { u->page++; return UI_ACT_REDRAW; }
            return UI_ACT_NONE;
        }
        if (key >= 3u && key <= 5u) {
            uint8_t m = (uint8_t)(u->page * 3u + (key - 3u));
            if (!ttg_ui_menu_selectable(u, m, receive_ms)) return UI_ACT_NONE;  /* 불가 메뉴 */
            u->menu   = m;
            u->screen = UI_TYPE;
            return UI_ACT_REDRAW;
        }
        return UI_ACT_NONE;

    case UI_TYPE:                                   /* 세부 종류 선택 */
        if (key == 15u || key == 16u) {
            u->variant = (uint8_t)(key - 15u);
            u->screen  = UI_CONFIRM;
            return UI_ACT_REDRAW;
        }
        return UI_ACT_NONE;

    case UI_CONFIRM:                                /* 최종 확인 */
        if (key == 6u) return UI_ACT_CONFIRM;       /* 판정·등록은 Task_Scheduler가 한다 */
        return UI_ACT_NONE;

    default:                                        /* UI_RESULT: 3초 동안 입력 무시 */
        return UI_ACT_NONE;
    }
}

void ttg_ui_confirm_result(TTG_UI *u, int reg_result, uint8_t order_no,
                           uint8_t any_menu_ok, uint32_t now_real)
{
    if (u->screen != UI_CONFIRM) return;
    if (reg_result == TTG_REG_OK) {
        show_result(u, RES_ORDER, order_no, now_real);          /* 주문번호 3초 */
    } else if (reg_result == TTG_REG_TOO_LATE && any_menu_ok) {
        u->page   = (uint8_t)(u->menu / 3u);                    /* 선택했던 메뉴 페이지, */
        u->screen = UI_MENU;                                    /* 입력 시간 유지 */
    } else if (reg_result == TTG_REG_TOO_LATE) {
        show_result(u, RES_NO_MENU, 0u, now_real);              /* 6종 모두 불가 */
    } else if (reg_result == TTG_REG_FULL) {
        show_result(u, RES_CLOSED, 0u, now_real);
    } else {
        go_home(u);
    }
}

int ttg_ui_tick(TTG_UI *u, uint32_t now_real)
{
    if (u->screen == UI_RESULT && (int32_t)(now_real - u->result_until) >= 0) {
        go_home(u);
        return 1;
    }
    return 0;
}
