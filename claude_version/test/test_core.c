/*
 * PC 자동 테스트: 최종 기획안의 표·예시 숫자를 그대로 검사한다.
 *   make test
 */
#include "ttg_core.h"
#include "ttg_ui.h"
#include "ttg_view.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)
#define SEC(s)   ((uint32_t)(s) * 1000u)          /* 기계시간 초 -> ms */
#define REAL(ms) ((uint32_t)(ms) * TTG_SPEED)      /* 현실 ms -> 기계 ms */

static uint32_t rx[TTG_MENU_COUNT];
static void estimate_all(const TTG_Store *s, uint32_t now) { uint8_t i; for (i = 0; i < TTG_MENU_COUNT; i++) rx[i] = ttg_receive_ms(s, i, now); }

/* Task_Clock + Kitchen + Scheduler를 10ms 현실 주기로 흉내 */
static void run_until(TTG_Store *s, uint32_t *real_ms, uint32_t target_real)
{
    while (*real_ms < target_real) {
        uint8_t no;
        *real_ms += 10u;
        if (ttg_kitchen_poll(s, REAL(*real_ms), &no)) ttg_start_next(s, REAL(*real_ms));
    }
}

static void test_skill_table(void)
{
    /* 8절 표: 기계 초 (상, 중, 하) */
    static const uint32_t expect[6][3] = {
        { 54, 60, 69 }, { 102, 120, 147 }, { 126, 150, 186 },
        { 252, 300, 372 }, { 96, 120, 156 }, { 144, 180, 234 } };
    uint8_t m;
    printf("[8절] 숙련도별 제조시간\n");
    for (m = 0; m < 6; m++) {
        CHECK(ttg_make_ms(m, TTG_SKILL_HIGH) == SEC(expect[m][0]));
        CHECK(ttg_make_ms(m, TTG_SKILL_MID)  == SEC(expect[m][1]));
        CHECK(ttg_make_ms(m, TTG_SKILL_LOW)  == SEC(expect[m][2]));
    }
    CHECK(ttg_make_ms(TTG_AMERICANO, TTG_SKILL_LOW) / TTG_SPEED == 11500u);   /* 현실 11.5초 */
    /* 5절 스위치 조합 */
    CHECK(ttg_skill_from_switches(0, 0) == TTG_SKILL_LOW);
    CHECK(ttg_skill_from_switches(1, 0) == TTG_SKILL_MID);
    CHECK(ttg_skill_from_switches(0, 1) == TTG_SKILL_MID);
    CHECK(ttg_skill_from_switches(1, 1) == TTG_SKILL_HIGH);
}

static void test_estimate_example(void)
{
    TTG_Store s;
    uint8_t no;
    printf("[11절] 기존 2분 + 대기 가능 5분 예시\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    ttg_register(&s, TTG_LATTE, 0, 0, 0, 0, &no);      /* 기존 주문 2분 */
    ttg_start_next(&s, 0);
    estimate_all(&s, 0);
    CHECK(ttg_existing_wait_ms(&s, 0) == SEC(120));
    CHECK(rx[TTG_AMERICANO] == SEC(180) && ttg_menu_ok(rx[TTG_AMERICANO], 5));
    CHECK(rx[TTG_LATTE]     == SEC(240) && ttg_menu_ok(rx[TTG_LATTE], 5));
    CHECK(rx[TTG_VANILLA]   == SEC(270) && ttg_menu_ok(rx[TTG_VANILLA], 5));
    CHECK(rx[TTG_SMOOTHIE]  == SEC(420) && !ttg_menu_ok(rx[TTG_SMOOTHIE], 5));
    CHECK(rx[TTG_ADE]       == SEC(240) && ttg_menu_ok(rx[TTG_ADE], 5));
    CHECK(rx[TTG_TEA]       == SEC(300) && ttg_menu_ok(rx[TTG_TEA], 5));   /* 같으면 가능 */
    /* 제조가 진행되면 실시간으로 줄어든다 */
    CHECK(ttg_receive_ms(&s, TTG_SMOOTHIE, SEC(120)) == SEC(300));
}

static void test_demo_timeline(void)
{
    TTG_Store s;
    uint32_t real = 0;
    uint8_t no;
    const TTG_Order *o;
    printf("[18절] 아메리카노·카페라떼·스무디 시연 타임라인\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    ttg_register(&s, TTG_AMERICANO, 1, 0, 0, 0, &no); ttg_start_next(&s, 0);
    ttg_register(&s, TTG_LATTE, 0, 0, 0, 0, &no);
    ttg_register(&s, TTG_SMOOTHIE, 0, 0, 0, 0, &no);
    CHECK(s.orders[0].state == TTG_MAKING && s.orders[1].state == TTG_WAITING);

    run_until(&s, &real, 9990);  CHECK(s.orders[0].state == TTG_MAKING);
    run_until(&s, &real, 10000); CHECK(s.orders[0].state == TTG_READY && s.orders[1].state == TTG_MAKING);
    CHECK(s.orders[1].start_v == s.orders[0].end_v);                 /* 같은 시점에 시작 */
    run_until(&s, &real, 13000); o = ttg_making_order(&s);
    CHECK(o && o->no == 2 && ttg_bar_cells(o, REAL(real)) == 2);     /* 15% -> 2칸 */
    run_until(&s, &real, 30000); CHECK(s.orders[1].state == TTG_READY && s.orders[2].state == TTG_MAKING);
    run_until(&s, &real, 33000); o = ttg_making_order(&s);
    CHECK(o && o->no == 3 && ttg_bar_cells(o, REAL(real)) == 0);     /* 0.96칸 -> 0칸 */
    run_until(&s, &real, 79990); CHECK(s.orders[2].state == TTG_MAKING);
    run_until(&s, &real, 80000); CHECK(s.orders[2].state == TTG_READY && ttg_making_order(&s) == 0);
    CHECK(s.done_count == 3);
}

static void test_skill_change(void)
{
    TTG_Store s;
    uint8_t no;
    printf("[13절] 숙련도 중 -> 하 변경 예시\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    ttg_register(&s, TTG_AMERICANO, 0, 0, 0, 0, &no); ttg_start_next(&s, 0);
    ttg_register(&s, TTG_LATTE, 0, 0, 0, 0, &no);
    ttg_register(&s, TTG_TEA, 1, 0, 0, 0, &no);
    ttg_set_skill(&s, TTG_SKILL_LOW);
    ttg_register(&s, TTG_AMERICANO, 0, 0, 0, 0, &no);
    ttg_register(&s, TTG_LATTE, 0, 0, 0, 0, &no);
    CHECK(s.orders[0].make_ms == SEC(60)  && s.orders[0].skill_pct == TTG_SKILL_MID);
    CHECK(s.orders[1].make_ms == SEC(120));
    CHECK(s.orders[2].make_ms == SEC(180));
    CHECK(s.orders[3].make_ms == SEC(69)  && s.orders[3].skill_pct == TTG_SKILL_LOW);
    CHECK(s.orders[4].make_ms == SEC(147));
    CHECK(no == 5);
    ttg_set_skill(&s, 77);                     /* 잘못된 값은 무시 */
    CHECK(s.skill_pct == TTG_SKILL_LOW);
}

static void test_order_limit(void)
{
    TTG_Store s;
    uint8_t no = 0, i;
    printf("[12절] 누적 10건, 번호 001~010, 재사용 없음\n");
    ttg_store_init(&s, TTG_SKILL_HIGH);
    for (i = 1; i <= 10; i++) {
        CHECK(ttg_register(&s, TTG_AMERICANO, 0, 0, 0, 0, &no) == TTG_REG_OK && no == i);
        ttg_start_next(&s, 0);
    }
    CHECK(ttg_register(&s, TTG_AMERICANO, 0, 0, 0, 0, &no) == TTG_REG_FULL);
    /* 모두 완료되어도 11번째는 받지 않는다 */
    { uint32_t real = 0; run_until(&s, &real, 200000); }
    CHECK(s.done_count == 10 && ttg_active_count(&s) == 0);
    CHECK(ttg_register(&s, TTG_AMERICANO, 0, 0, 0, 0, &no) == TTG_REG_FULL);
}

static void test_idle_start(void)
{
    TTG_Store s;
    uint8_t no;
    printf("[15절] 직원이 쉬던 중 들어온 주문은 접수 시각에 시작\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    ttg_register(&s, TTG_AMERICANO, 0, 0, 0, 0, &no); ttg_start_next(&s, 0);
    ttg_kitchen_poll(&s, SEC(60), &no);
    ttg_register(&s, TTG_ADE, 0, 0, 0, SEC(500), &no); ttg_start_next(&s, SEC(500));
    CHECK(s.orders[1].start_v == SEC(500) && s.orders[1].end_v == SEC(620));
}

static uint8_t key(TTG_UI *u, uint8_t k, uint32_t now) { return ttg_ui_key(u, k, rx, 0, now); }

static void test_ui_time_input(void)
{
    TTG_UI u;
    TTG_Store s;
    uint8_t k;
    printf("[4·10절] 버튼 배정과 시간 설정\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    estimate_all(&s, 0);
    ttg_ui_init(&u);
    for (k = 1; k <= 20; k++) if (k != 19 && k != 20) CHECK(key(&u, k, 0) == UI_ACT_NONE && u.screen == UI_HOME);
    key(&u, 20, 0);
    CHECK(u.screen == UI_TIME && u.minutes == 0 && u.timed == 1);
    CHECK(key(&u, 6, 0) == UI_ACT_NONE && u.screen == UI_TIME);      /* 0분 ENTER: 유지 */
    CHECK(key(&u, 10, 0) == UI_ACT_NONE && u.minutes == 0);          /* 0 아래로 안 감 */
    key(&u, 13, 0); key(&u, 9, 0); key(&u, 9, 0);
    CHECK(u.minutes == 17);                                          /* 17분 입력 예시 */
    key(&u, 11, 0); CHECK(u.minutes == 5);
    key(&u, 12, 0); CHECK(u.minutes == 10);
    key(&u, 14, 0); CHECK(u.minutes == 20);
    for (k = 0; k < 20; k++) key(&u, 9, 0);
    CHECK(u.minutes == 30);                                          /* 최대 30 */
    for (k = 1; k <= 20; k++) if (!(k == 6 || (k >= 9 && k <= 14))) CHECK(key(&u, k, 0) == UI_ACT_NONE);
    key(&u, 6, 0);
    CHECK(u.screen == UI_MENU && u.page == 0 && u.minutes == 30);
    /* 다시 S20을 누르면 매번 0분 */
    ttg_ui_init(&u); key(&u, 20, 0); CHECK(u.minutes == 0);
}

static void test_ui_menu_flow(void)
{
    TTG_UI u;
    TTG_Store s;
    uint8_t no, i;
    printf("[6·9절] 일반 주문 흐름, 페이지 경계, 결과 3초\n");
    ttg_store_init(&s, TTG_SKILL_LOW);
    for (i = 0; i < 9; i++) ttg_register(&s, TTG_SMOOTHIE, 0, 0, 0, 0, &no);     /* 아주 긴 대기열 */
    ttg_start_next(&s, 0);
    estimate_all(&s, 0);
    ttg_ui_init(&u);
    key(&u, 19, 0);
    CHECK(u.screen == UI_MENU && u.timed == 0);
    CHECK(key(&u, 17, 0) == UI_ACT_NONE && u.page == 0);            /* 첫 페이지에서 S17 유지 */
    key(&u, 18, 0); CHECK(u.page == 1);
    CHECK(key(&u, 18, 0) == UI_ACT_NONE && u.page == 1);            /* 마지막 페이지에서 S18 유지 */
    key(&u, 17, 0); key(&u, 3, 0);
    CHECK(u.screen == UI_TYPE && u.menu == TTG_AMERICANO);          /* 일반 주문은 시간과 무관하게 선택 */
    CHECK(key(&u, 6, 0) == UI_ACT_NONE);                            /* 종류 선택 전 ENTER 무시 */
    key(&u, 16, 0);
    CHECK(u.screen == UI_CONFIRM && u.variant == 1);
    CHECK(key(&u, 6, 0) == UI_ACT_CONFIRM);
    CHECK(ttg_register(&s, u.menu, u.variant, u.timed, u.minutes, 0, &no) == TTG_REG_OK && no == 10);
    ttg_ui_confirm_result(&u, TTG_REG_OK, no, 1, 1000);
    CHECK(u.screen == UI_RESULT && u.result == RES_ORDER && u.result_no == 10);
    CHECK(key(&u, 19, 1500) == UI_ACT_NONE);                        /* 결과 화면 중 입력 무시 */
    CHECK(ttg_ui_tick(&u, 3999) == 0 && u.screen == UI_RESULT);
    CHECK(ttg_ui_tick(&u, 4000) == 1 && u.screen == UI_HOME);       /* 현실 3초 후 */
    /* 10건 접수 후 초기 화면에서 주문 시작 불가 */
    CHECK(ttg_ui_key(&u, 19, rx, 1, 5000) == UI_ACT_NONE && u.screen == UI_HOME);
}

static void test_ui_timed_recheck(void)
{
    TTG_UI u;
    TTG_Store s;
    uint8_t no = 0;
    int r;
    printf("[10절] 최종 확인 중 숙련도 변경 예시 (스무디 5분)\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    estimate_all(&s, 0);
    ttg_ui_init(&u);
    key(&u, 20, 0); key(&u, 11, 0); key(&u, 6, 0);                  /* 5분 */
    key(&u, 18, 0);
    CHECK(ttg_ui_menu_selectable(&u, TTG_SMOOTHIE, rx));            /* 정확히 5분 -> 가능 */
    key(&u, 3, 0); key(&u, 15, 0);
    CHECK(u.screen == UI_CONFIRM && u.menu == TTG_SMOOTHIE);
    ttg_set_skill(&s, TTG_SKILL_LOW);                               /* ENTER 전에 '하'로 변경 */
    CHECK(key(&u, 6, 0) == UI_ACT_CONFIRM);
    r = ttg_register(&s, u.menu, u.variant, u.timed, u.minutes, 0, &no);
    CHECK(r == TTG_REG_TOO_LATE && s.order_count == 0);            /* 번호 발급 없음 */
    CHECK(ttg_receive_ms(&s, TTG_SMOOTHIE, 0) == SEC(372));         /* 6분 12초 */
    estimate_all(&s, 0);
    ttg_ui_confirm_result(&u, r, 0, (uint8_t)ttg_any_menu_ok(rx, u.minutes), 100);
    CHECK(u.screen == UI_MENU && u.page == 1 && u.minutes == 5);    /* 시간 유지, 그 페이지로 */
    CHECK(!ttg_ui_menu_selectable(&u, TTG_SMOOTHIE, rx));
    CHECK(key(&u, 3, 0) == UI_ACT_NONE && u.screen == UI_MENU);     /* 불가 메뉴 선택 제한 */
    key(&u, 4, 0); CHECK(u.screen == UI_TYPE && u.menu == TTG_ADE);
}

static void test_ui_no_menu(void)
{
    TTG_UI u;
    TTG_Store s;
    uint8_t no;
    printf("[10절] 6종 모두 불가 -> NO AVAILABLE MENU 3초\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    ttg_register(&s, TTG_SMOOTHIE, 0, 0, 0, 0, &no); ttg_start_next(&s, 0);   /* 5분 남음 */
    estimate_all(&s, 0);
    ttg_ui_init(&u);
    key(&u, 20, 0); key(&u, 11, 0);
    CHECK(key(&u, 6, 2000) == UI_ACT_REDRAW);
    CHECK(u.screen == UI_RESULT && u.result == RES_NO_MENU);
    CHECK(ttg_ui_tick(&u, 4999) == 0);
    CHECK(ttg_ui_tick(&u, 5000) == 1 && u.screen == UI_HOME);
    /* 제조는 계속 진행됨 */
    CHECK(ttg_kitchen_poll(&s, SEC(300), &no) == 1 && no == 1);
}

static void test_lcd(void)
{
    TTG_Store s;
    uint8_t no;
    char a[17], b[17];
    printf("[16·17절] 문자 LCD\n");
    ttg_store_init(&s, TTG_SKILL_MID);
    ttg_view_lcd(&s, 0, 0, a, b);
    CHECK(strcmp(a, "NO ORDER        ") == 0);
    ttg_register(&s, TTG_AMERICANO, 0, 0, 0, 0, &no); ttg_start_next(&s, 0);
    ttg_view_lcd(&s, SEC(30), 0, a, b);                              /* 절반 -> 8칸 */
    CHECK(strcmp(a, "001 AMERICANO   ") == 0);
    CHECK(b[7] == TTG_LCD_CELL_FULL && b[8] == TTG_LCD_CELL_EMPTY && strlen(b) == 16);
    ttg_view_lcd(&s, SEC(30), 1, a, b);
    CHECK(strcmp(a, "ORDER 001 READY ") == 0 && strcmp(b, "PICK UP         ") == 0);
    CHECK(ttg_text_width("NO AVAILABLE MENU", 1) <= 128u);
}

int main(void)
{
    test_skill_table();
    test_estimate_example();
    test_demo_timeline();
    test_skill_change();
    test_order_limit();
    test_idle_start();
    test_ui_time_input();
    test_ui_menu_flow();
    test_ui_timed_recheck();
    test_ui_no_menu();
    test_lcd();
    printf(fails ? "\n실패 %d건\n" : "\n모든 테스트 통과\n", fails);
    return fails ? 1 : 0;
}
