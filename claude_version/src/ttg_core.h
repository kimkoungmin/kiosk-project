/*
 * ttg_core.h - TIME TO GO 주문/시간 계산 로직 (보드·RTOS와 무관한 순수 C)
 *
 * 모든 시간 단위는 "기계시간 ms"(6배속 가상시계)다.
 *   기계 1분 = 60000 ms = 현실 10초
 * 이 파일의 함수는 공유 데이터 보호(뮤텍스)를 하지 않는다. 호출하는 Task가 보호한다.
 */
#ifndef TTG_CORE_H
#define TTG_CORE_H

#include <stdint.h>

#define TTG_MAX_ORDERS     10u      /* 한 번 실행에 누적 최대 10건 (001~010)   */
#define TTG_MENU_COUNT     6u
#define TTG_MIN_MINUTES    1u       /* 시간제한 주문 확정 가능 범위 1~30분     */
#define TTG_MAX_MINUTES    30u
#define TTG_SPEED          6u       /* 기계시간 = 현실시간 x 6                 */
#define TTG_BAR_CELLS      16u      /* 문자 LCD 진행 막대 칸 수               */

/* 숙련도 계수(%) : 상 0.8 / 중 1.0 / 하 1.3 */
#define TTG_SKILL_HIGH     80u
#define TTG_SKILL_MID      100u
#define TTG_SKILL_LOW      130u

/* 메뉴 번호: 1페이지 0~2, 2페이지 3~5 */
enum { TTG_AMERICANO = 0, TTG_LATTE, TTG_VANILLA, TTG_SMOOTHIE, TTG_ADE, TTG_TEA };

/* 주문 상태 */
enum { TTG_WAITING = 0, TTG_MAKING, TTG_READY };

/* 최종 등록 결과 */
enum { TTG_REG_OK = 0, TTG_REG_FULL, TTG_REG_TOO_LATE, TTG_REG_INVALID };

typedef struct {
    uint8_t  no;          /* 주문번호 1~10                                  */
    uint8_t  menu;        /* 0~5                                            */
    uint8_t  variant;     /* 0 = S15 세부 종류 1, 1 = S16 세부 종류 2        */
    uint8_t  timed;       /* 1 = 시간제한 주문                              */
    uint8_t  minutes;     /* 시간제한 주문의 대기 가능시간(분), 일반 주문은 0 */
    uint8_t  skill_pct;   /* 확정 순간의 숙련도 (고정 저장)                 */
    uint8_t  state;       /* WAITING / MAKING / READY                       */
    uint32_t make_ms;     /* 확정 순간의 제조시간 (고정 저장)               */
    uint32_t reg_v;       /* 접수 시각 (기계시간)                           */
    uint32_t start_v;     /* 제조 시작 시각                                 */
    uint32_t end_v;       /* 제조 완료 예정 시각 = start_v + make_ms         */
} TTG_Order;

typedef struct {
    TTG_Order orders[TTG_MAX_ORDERS];
    uint8_t   order_count;   /* 누적 접수 건수 (= 마지막 주문번호)            */
    uint8_t   current;       /* 지금 만들거나 다음에 만들 주문의 배열 칸     */
    uint8_t   making;        /* 1 = orders[current]가 MAKING                 */
    uint8_t   skill_pct;     /* 현재 직원 숙련도 (신규 주문에 적용)          */
    uint32_t  free_v;        /* 직원이 마지막으로 손이 빈 시각               */
    uint32_t  done_count;    /* 완료(READY) 건수                             */
} TTG_Store;

/* 메뉴 시간표 */
uint32_t ttg_machine_ms(uint8_t menu);
uint32_t ttg_hand_ms(uint8_t menu);
uint32_t ttg_make_ms(uint8_t menu, uint8_t skill_pct);   /* 기계 + 수작업 x 계수 */

uint8_t  ttg_skill_from_switches(uint8_t sw1_on, uint8_t sw2_on);
int      ttg_skill_valid(uint8_t skill_pct);

void     ttg_store_init(TTG_Store *s, uint8_t skill_pct);
void     ttg_set_skill(TTG_Store *s, uint8_t skill_pct);  /* 이미 접수된 주문은 그대로 */

/* 시간 계산 (Task_Estimator가 사용) */
uint32_t ttg_remaining_ms(const TTG_Order *o, uint32_t now_v);
uint32_t ttg_existing_wait_ms(const TTG_Store *s, uint32_t now_v);
uint32_t ttg_receive_ms(const TTG_Store *s, uint8_t menu, uint32_t now_v);
int      ttg_menu_ok(uint32_t receive_ms, uint8_t minutes);        /* 예상 수령 <= 대기 가능 */
int      ttg_any_menu_ok(const uint32_t receive_ms[TTG_MENU_COUNT], uint8_t minutes);

/* 주문 등록 / 제조 진행 (Task_Scheduler, Task_Kitchen이 사용) */
int      ttg_register(TTG_Store *s, uint8_t menu, uint8_t variant, uint8_t timed,
                      uint8_t minutes, uint32_t now_v, uint8_t *out_no);
int      ttg_start_next(TTG_Store *s, uint32_t now_v);            /* 1 = 새로 시작함 */
int      ttg_kitchen_poll(TTG_Store *s, uint32_t now_v, uint8_t *done_no);  /* 1 = 완료 */

const TTG_Order *ttg_making_order(const TTG_Store *s);             /* 없으면 0 */
uint8_t  ttg_bar_cells(const TTG_Order *o, uint32_t now_v);        /* 0~16 */
uint8_t  ttg_active_count(const TTG_Store *s);                     /* WAITING+MAKING */

#endif
