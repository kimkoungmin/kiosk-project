/*
 * ttg_core.c - TIME TO GO 주문/시간 계산 로직
 * 최종 기획안 5, 7, 8, 11, 12, 13, 15, 16절 구현.
 */
#include "ttg_core.h"
#include <string.h>

/* 7절 메뉴별 제조시간 (숙련도 '중' 기준, 단위 초) */
static const uint16_t k_machine_s[TTG_MENU_COUNT] = { 30, 30,  30,  60,   0,   0 };
static const uint16_t k_hand_s[TTG_MENU_COUNT]    = { 30, 90, 120, 240, 120, 180 };

/* 두 기계시각의 앞뒤 비교. 32비트가 한 바퀴 돌아도 안전하다. */
static int32_t tdiff(uint32_t a, uint32_t b) { return (int32_t)(a - b); }

uint32_t ttg_machine_ms(uint8_t menu)
{
    return (menu < TTG_MENU_COUNT) ? (uint32_t)k_machine_s[menu] * 1000u : 0u;
}

uint32_t ttg_hand_ms(uint8_t menu)
{
    return (menu < TTG_MENU_COUNT) ? (uint32_t)k_hand_s[menu] * 1000u : 0u;
}

/* 제조시간 = 기계 작업시간 + 수작업 시간 x 숙련도 계수 */
uint32_t ttg_make_ms(uint8_t menu, uint8_t skill_pct)
{
    if (menu >= TTG_MENU_COUNT) return 0u;
    return ttg_machine_ms(menu) + ttg_hand_ms(menu) * skill_pct / 100u;
}

/* 5절: 둘 다 OFF=하, 하나만 ON=중, 둘 다 ON=상 */
uint8_t ttg_skill_from_switches(uint8_t sw1_on, uint8_t sw2_on)
{
    uint8_t n = (uint8_t)((sw1_on ? 1u : 0u) + (sw2_on ? 1u : 0u));
    if (n == 2u) return TTG_SKILL_HIGH;
    if (n == 1u) return TTG_SKILL_MID;
    return TTG_SKILL_LOW;
}

int ttg_skill_valid(uint8_t p)
{
    return p == TTG_SKILL_HIGH || p == TTG_SKILL_MID || p == TTG_SKILL_LOW;
}

void ttg_store_init(TTG_Store *s, uint8_t skill_pct)
{
    memset(s, 0, sizeof(*s));
    s->skill_pct = ttg_skill_valid(skill_pct) ? skill_pct : TTG_SKILL_MID;
}

/* 13절: 신규 주문에만 적용. 이미 저장된 make_ms는 바꾸지 않는다. */
void ttg_set_skill(TTG_Store *s, uint8_t skill_pct)
{
    if (ttg_skill_valid(skill_pct)) s->skill_pct = skill_pct;
}

/* 15절: 남은 제조시간 = max(0, 완료 예정시각 - 현재 기계시각) */
uint32_t ttg_remaining_ms(const TTG_Order *o, uint32_t now_v)
{
    int32_t d;
    if (o->state == TTG_READY) return 0u;
    if (o->state == TTG_WAITING) return o->make_ms;
    d = tdiff(o->end_v, now_v);
    return d > 0 ? (uint32_t)d : 0u;
}

/* 11절: 기존 대기시간 = MAKING 남은 시간 + WAITING 고정 제조시간 합 */
uint32_t ttg_existing_wait_ms(const TTG_Store *s, uint32_t now_v)
{
    uint32_t sum = 0u;
    uint8_t i;
    for (i = s->current; i < s->order_count; i++) {
        sum += ttg_remaining_ms(&s->orders[i], now_v);
    }
    return sum;
}

/* 11절: 예상 수령시간 = 기존 대기시간 + 신규 음료 제조시간(현재 숙련도) */
uint32_t ttg_receive_ms(const TTG_Store *s, uint8_t menu, uint32_t now_v)
{
    return ttg_existing_wait_ms(s, now_v) + ttg_make_ms(menu, s->skill_pct);
}

/* 주문 가능 조건: 예상 수령시간 <= 대기 가능시간 (같으면 가능) */
int ttg_menu_ok(uint32_t receive_ms, uint8_t minutes)
{
    return receive_ms <= (uint32_t)minutes * 60000u;
}

int ttg_any_menu_ok(const uint32_t receive_ms[TTG_MENU_COUNT], uint8_t minutes)
{
    uint8_t i;
    for (i = 0; i < TTG_MENU_COUNT; i++) {
        if (ttg_menu_ok(receive_ms[i], minutes)) return 1;
    }
    return 0;
}

/*
 * 12절: 최종 ENTER 시 등록. 같은 시점의 대기열과 숙련도로 판정하고 바로 등록한다.
 * 숙련도와 제조시간은 주문에 고정 저장한다(13절).
 */
int ttg_register(TTG_Store *s, uint8_t menu, uint8_t variant, uint8_t timed,
                 uint8_t minutes, uint32_t now_v, uint8_t *out_no)
{
    TTG_Order *o;

    if (menu >= TTG_MENU_COUNT || variant > 1u) return TTG_REG_INVALID;
    if (timed && (minutes < TTG_MIN_MINUTES || minutes > TTG_MAX_MINUTES)) return TTG_REG_INVALID;
    if (s->order_count >= TTG_MAX_ORDERS) return TTG_REG_FULL;        /* 배열 범위 검사 */
    if (timed && !ttg_menu_ok(ttg_receive_ms(s, menu, now_v), minutes)) return TTG_REG_TOO_LATE;

    o = &s->orders[s->order_count];
    memset(o, 0, sizeof(*o));
    o->no        = (uint8_t)(s->order_count + 1u);   /* 001부터 순서대로, 재사용 없음 */
    o->menu      = menu;
    o->variant   = variant;
    o->timed     = timed ? 1u : 0u;
    o->minutes   = timed ? minutes : 0u;
    o->skill_pct = s->skill_pct;
    o->make_ms   = ttg_make_ms(menu, s->skill_pct);
    o->state     = TTG_WAITING;
    o->reg_v     = now_v;
    s->order_count++;
    if (out_no) *out_no = o->no;
    return TTG_REG_OK;
}

/*
 * 15절: 직원이 비어 있고 대기 주문이 있으면 맨 앞 주문을 시작한다.
 * 시작 시각 = max(직원이 손이 빈 시각, 그 주문의 접수 시각)
 * -> 앞 주문 완료와 "같은 시점"에 다음 제조가 시작되고, Task 지연이 시간 오차를 만들지 않는다.
 */
int ttg_start_next(TTG_Store *s, uint32_t now_v)
{
    TTG_Order *o;
    uint32_t start;

    if (s->making || s->current >= s->order_count) return 0;
    o = &s->orders[s->current];
    start = (tdiff(o->reg_v, s->free_v) > 0) ? o->reg_v : s->free_v;
    if (tdiff(start, now_v) > 0) start = now_v;      /* 미래 시각으로는 시작하지 않음 */
    o->state   = TTG_MAKING;
    o->start_v = start;
    o->end_v   = start + o->make_ms;
    s->making  = 1u;
    return 1;
}

/* 15·16절: 남은 시간이 0이 되면 READY로 바꾸고 직원을 비운다. */
int ttg_kitchen_poll(TTG_Store *s, uint32_t now_v, uint8_t *done_no)
{
    TTG_Order *o;

    if (!s->making) return 0;
    o = &s->orders[s->current];
    if (tdiff(o->end_v, now_v) > 0) return 0;
    o->state  = TTG_READY;
    s->free_v = o->end_v;          /* 완료 순간 = 직원이 손이 빈 순간 */
    s->making = 0u;
    s->current++;
    s->done_count++;
    if (done_no) *done_no = o->no;
    return 1;
}

const TTG_Order *ttg_making_order(const TTG_Store *s)
{
    return s->making ? &s->orders[s->current] : (const TTG_Order *)0;
}

/* 16절: 채운 칸 수 = floor(16 x 제조 경과시간 / 고정 제조시간) */
uint8_t ttg_bar_cells(const TTG_Order *o, uint32_t now_v)
{
    int32_t el;
    uint32_t e;
    if (o == 0 || o->make_ms == 0u) return 0u;
    if (o->state == TTG_READY) return TTG_BAR_CELLS;
    if (o->state != TTG_MAKING) return 0u;
    el = tdiff(now_v, o->start_v);
    e = el > 0 ? (uint32_t)el : 0u;
    if (e > o->make_ms) e = o->make_ms;
    /* 16 x 372000 = 5,952,000 : 32비트 안에서 안전 */
    return (uint8_t)((TTG_BAR_CELLS * e) / o->make_ms);
}

uint8_t ttg_active_count(const TTG_Store *s)
{
    return (uint8_t)(s->order_count - s->current);
}
