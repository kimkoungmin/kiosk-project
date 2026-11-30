/*
 * app_TimeToGo.c - TIME TO GO 키오스크 (STM32-RTOS 실습 보드, uC/OS-II)
 *
 * 수업 실습 프로젝트(app_ExNN_*.c)를 이 파일로 바꿔 넣어 빌드한다.
 * 함께 넣을 파일: ttg_core.c, ttg_ui.c, ttg_view.c, ttg_font.c (+ 같은 이름의 .h, ttg_text.h, ttg_config.h)
 *
 * 응용 Task 10개 (최종 기획안 20절)
 *   Clock     : 공통 6배속 가상시계. 10ms마다 기준 시각 갱신 후 Kitchen을 깨운다.
 *   Kitchen   : 제조 중 음료의 완료 감지 -> 완료 이벤트를 Scheduler·Alert로 전달
 *   Input     : 부팅 시 SW1·SW2 읽기, 버튼 스캔, 30ms 디바운싱, 1회 입력
 *   Scheduler : 주문 배열의 유일한 변경 주체. 최종 등록, 다음 음료 시작, 숙련도 변경
 *   Order     : 고객 화면 단계(주문 방식, 시간, 메뉴, 종류, ENTER)
 *   Estimator : 6개 메뉴 예상 수령시간 계산 (100ms)
 *   Alert     : 완료 시 LED·부저 현실 3초
 *   Display   : GLCD(고객 화면)와 문자 LCD(진행 막대, PICK UP, NO ORDER)의 유일한 출력 주체
 *   UART      : 관리자 PC 명령 (숙련도 변경, 상태 조회)
 *   Monitor   : CPU 사용률, 문맥 전환, 스택 사용량 측정
 *
 * 공유 데이터는 g_mutex로 보호하고, 짧게 잡았다가 바로 놓는다.
 * 장치별 출력 주체: GLCD·문자 LCD = Display, LED·부저 = Alert, UART = UART Task
 */
#include "includes.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "ttg_config.h"
#include "ttg_core.h"
#include "ttg_ui.h"
#include "ttg_view.h"

/* 수업 드라이버 함수 (PE12864_drv_5x7eng.c, I2C_LCD_drv.c, BSP_evm2.c) */
extern void GLCD_command(uint8_t command);
extern void GLCD_data(uint8_t character);

/* ------------------------------------------------------------------ 설정 확인 */
/* 정의되어 있는데 0으로 꺼 둔 경우에만 멈춘다 (버전마다 없는 이름이 있음) */
#if defined(OS_MAX_QS) && (OS_MAX_QS < 3u)
#error "os_cfg.h: OS_MAX_QS >= 3 필요 (키, 스케줄러, 알림 큐)"
#endif
#if (defined(OS_MUTEX_EN) && OS_MUTEX_EN == 0u) || (defined(OS_FLAG_EN) && OS_FLAG_EN == 0u) || \
    (defined(OS_Q_EN) && OS_Q_EN == 0u) || (defined(OS_MBOX_EN) && OS_MBOX_EN == 0u) || \
    (defined(OS_SEM_EN) && OS_SEM_EN == 0u)
#error "os_cfg.h: MUTEX, FLAG, Q, MBOX, SEM 기능을 켜야 합니다"
#endif
#if defined(OS_MAX_EVENTS) && (OS_MAX_EVENTS < 12u)
#error "os_cfg.h: OS_MAX_EVENTS >= 12 필요 (이 앱 6개 + COMMRTOS 세마포어 4개 + 여유)"
#endif
#if defined(OS_MAX_TASKS) && (OS_MAX_TASKS < 11u)
#error "os_cfg.h: OS_MAX_TASKS >= 11 필요 (응용 Task 10개 + 시작 Task)"
#endif
#if defined(OS_LOWEST_PRIO) && (OS_LOWEST_PRIO < 22u)
#error "os_cfg.h: OS_LOWEST_PRIO >= 22 필요 (응용 Task 우선순위 10~19 + Idle/Stat)"
#endif
#if defined(OS_TASK_CREATE_EXT_EN) && OS_TASK_CREATE_EXT_EN == 0u
#error "os_cfg.h: OS_TASK_CREATE_EXT_EN = 1 필요 (스택 사용량 확인)"
#endif
#if defined(OS_SCHED_LOCK_EN) && OS_SCHED_LOCK_EN == 0u
#error "os_cfg.h: OS_SCHED_LOCK_EN = 1 필요 (GLCD 전송 보호)"
#endif

/* uC/OS-II 2.8x(OS_NO_ERR)와 2.9x(OS_ERR_NONE) 모두 지원 */
#ifndef OS_ERR_NONE
#define OS_ERR_NONE OS_NO_ERR
#endif

/* 버전 차이: 2.8x는 OSVersion()=286(x100), 스택 사용량 단위 바이트
             2.9x는 OSVersion()=29300(x10000), 스택 사용량 단위 OS_STK 칸 */
#if OS_VERSION >= 10000u
#define TTG_OS_VER_DIV      10000u
#define TTG_STK_USED_UNIT   sizeof(OS_STK)
#else
#define TTG_OS_VER_DIV      100u
#define TTG_STK_USED_UNIT   1u
#endif

#define MS2TICKS(ms)  ((INT16U)((((uint32_t)(ms)) * OS_TICKS_PER_SEC + 999u) / 1000u))

/* ------------------------------------------------------------------ Task 스택 */
static OS_STK StkStart[TTG_STK_SIZE];
static OS_STK StkClock[TTG_STK_SIZE];
static OS_STK StkKitchen[TTG_STK_SIZE];
static OS_STK StkInput[TTG_STK_SIZE];
static OS_STK StkScheduler[TTG_STK_SIZE];
static OS_STK StkOrder[TTG_STK_SIZE];
static OS_STK StkEstimator[TTG_STK_SIZE];
static OS_STK StkAlert[TTG_STK_SIZE];
static OS_STK StkDisplay[TTG_STK_SIZE_BIG];
static OS_STK StkUART[TTG_STK_SIZE_BIG];
static OS_STK StkMonitor[TTG_STK_SIZE];

/* ------------------------------------------------------------------ RTOS 객체 */
static OS_EVENT    *g_mutex;          /* 공유 데이터 보호                         */
static OS_EVENT    *g_keyQ;           /* Input -> Order : 버튼 번호               */
static OS_EVENT    *g_schedQ;         /* -> Scheduler : 주문 확정, 완료, 숙련도    */
static OS_EVENT    *g_alertQ;         /* Kitchen -> Alert : 완료 주문번호         */
static OS_EVENT    *g_replyMbox;      /* Scheduler -> Order : 최종 판정 결과      */
static OS_EVENT    *g_clockSem;       /* Clock -> Kitchen : 시각 갱신 알림        */
static OS_FLAG_GRP *g_flags;          /* 화면 갱신이 필요한 사건                  */

static void *g_keyQTbl[16];
static void *g_schedQTbl[16];
static void *g_alertQTbl[TTG_MAX_ORDERS];

#define FLAG_SCREEN   0x01u           /* 고객 화면 변경 (Order)       */
#define FLAG_ORDER    0x02u           /* 주문 접수 (Scheduler)        */
#define FLAG_DONE     0x04u           /* 제조 완료 (Kitchen)          */
#define FLAG_ALERT    0x08u           /* 알림 시작/종료 (Alert)       */
#define FLAG_ALL      (FLAG_SCREEN | FLAG_ORDER | FLAG_DONE | FLAG_ALERT)

/* Scheduler 메시지: 상위 8비트 = 종류, 하위 24비트 = 값 (0이 되지 않게 종류는 1부터) */
#define MSG_SKILL     1u
#define MSG_DONE      2u
#define MSG_CONFIRM   3u
#define MSG_MAKE(t, v) ((void *)(uintptr_t)((((uint32_t)(t)) << 24) | ((uint32_t)(v) & 0xFFFFFFu)))
#define MSG_TYPE(m)    ((uint32_t)(uintptr_t)(m) >> 24)
#define MSG_VAL(m)     ((uint32_t)(uintptr_t)(m) & 0xFFFFFFu)

/* ------------------------------------------------------------------ 공유 데이터 (g_mutex) */
static TTG_Store g_store;             /* 주문 배열 (변경: Scheduler, Kitchen의 완료 표시)   */
static TTG_UI    g_ui;                /* 고객 화면 상태 (변경: Order)                       */
static uint32_t  g_vnow;              /* 공통 가상시계 기계 ms (변경: Clock)                */
static uint32_t  g_receive[TTG_MENU_COUNT]; /* 예상 수령시간 (변경: Estimator)              */
static uint8_t   g_alert_no;          /* 알림 중인 주문번호, 0 = 없음 (변경: Alert)         */
static uint32_t  g_alert_start;       /* 알림 시작 현실 ms                                  */
static uint8_t   g_keylog;            /* UART KEYLOG ON/OFF                                 */
static uint8_t   g_keylog_raw, g_keylog_key, g_keylog_seq;
static uint32_t  g_ctx_per_sec;       /* Monitor 측정값                                     */
static uint32_t  g_stk_used[10];
static uint32_t  g_key_drops;

static uint32_t  g_t0_ticks;          /* 가상시계 0점 */

static void lock(void)   { INT8U e; OSMutexPend(g_mutex, 0, &e); }
static void unlock(void) { (void)OSMutexPost(g_mutex); }
static void flag(OS_FLAGS f) { INT8U e; (void)OSFlagPost(g_flags, f, OS_FLAG_SET, &e); }

/* 현실 ms (OSTimeGet 기준) */
static uint32_t real_ms(void)
{
#if OS_TICKS_PER_SEC == 1000u
    return (uint32_t)OSTimeGet();
#else
    return (uint32_t)(((uint64_t)OSTimeGet() * 1000u) / OS_TICKS_PER_SEC);
#endif
}

/* ================================================================== T6 Task_Clock */
/* 기계 경과시간 = 현실 경과시간 x 6. 누적이 아니라 매번 OSTimeGet에서 계산해 오차가 쌓이지 않는다. */
static void Task_Clock(void *p)
{
    (void)p;
    for (;;) {
        uint32_t v = (real_ms() - g_t0_ticks) * TTG_SPEED;
        lock();
        g_vnow = v;
        unlock();
        (void)OSSemPost(g_clockSem);              /* Kitchen에게 "새 시각" 알림 */
        OSTimeDly(MS2TICKS(10));
    }
}

/* ================================================================== T5 Task_Kitchen */
static void Task_Kitchen(void *p)
{
    INT8U err, no;
    int done;
    (void)p;
    for (;;) {
        OSSemPend(g_clockSem, 0, &err);
        lock();
        done = ttg_kitchen_poll(&g_store, g_vnow, &no);   /* 남은 시간 0 -> READY */
        unlock();
        if (done) {
            (void)OSQPost(g_schedQ, MSG_MAKE(MSG_DONE, no));        /* 다음 음료 시작 요청 */
            (void)OSQPost(g_alertQ, (void *)(uintptr_t)no);         /* LED·부저·PICK UP    */
            flag(FLAG_DONE);
        }
    }
}

/* ================================================================== T1 Task_Input */
static const uint8_t k_keymap[16] = TTG_KEYMAP;

static uint8_t read_level(GPIO_TypeDef *port, uint16_t pin) { return (uint8_t)GPIO_ReadInputDataBit(port, pin); }

/* 행 선택: 수업 KEY.C KeySelRow()와 같음 (선택 행 LOW, 나머지 HIGH / 255 = 모두 LOW) */
static void key_row(uint8_t row)
{
    static const uint16_t rows[4] = { GPIO_Pin_4, GPIO_Pin_5, GPIO_Pin_6, GPIO_Pin_7 };
    uint8_t r;
    for (r = 0; r < 4u; r++) {
        if (row == 255u || r == row) GPIO_ResetBits(GPIOE, rows[r]);
        else                         GPIO_SetBits(GPIOE, rows[r]);
    }
}

/* 지금 눌린 버튼: 0 = 없음, 3~20 = S번호, 255 = 두 개 이상 */
static uint8_t key_scan(uint8_t *raw_code)
{
    uint8_t r, c, cols, count = 0, key = 0;
    *raw_code = 255u;
    if (read_level(TTG_S19_PORT, TTG_S19_PIN) == 0u) { count++; key = 19u; }
    if (read_level(TTG_S20_PORT, TTG_S20_PIN) == 0u) { count++; key = 20u; }
    for (r = 0; r < 4u; r++) {
        key_row(r);
        Delay_us(5);
        cols = (uint8_t)(GPIOE->IDR & 0x0Fu);
        for (c = 0; c < 4u; c++) {
            if (cols & (1u << c)) { count++; *raw_code = (uint8_t)(r * 4u + c); key = k_keymap[*raw_code]; }
        }
    }
    key_row(255u);
    if (count == 0u) return 0u;
    return count == 1u ? key : 255u;
}

static uint8_t read_switch(GPIO_TypeDef *port, uint16_t pin)
{
    uint8_t i, on = 0;
    for (i = 0; i < 5u; i++) {                          /* 5번 읽어 다수결 */
        if (read_level(port, pin) == TTG_SW_ON_LEVEL) on++;
        OSTimeDly(MS2TICKS(10));
    }
    return on >= 3u;
}

static void Task_Input(void *p)
{
    uint8_t prev = 0, same = 0, stable = 0, raw = 255u, key;
    (void)p;

    /* 5절: 부팅 시 SW1·SW2로 초기 숙련도 */
    {
        uint8_t sw1 = read_switch(TTG_SW1_PORT, TTG_SW1_PIN);
        uint8_t sw2 = read_switch(TTG_SW2_PORT, TTG_SW2_PIN);
        (void)OSQPost(g_schedQ, MSG_MAKE(MSG_SKILL, ttg_skill_from_switches(sw1, sw2)));
    }

    for (;;) {
        key = key_scan(&raw);
        if (key == prev) { if (same < TTG_DEBOUNCE_SAMPLES) same++; }
        else             { prev = key; same = 1u; }

        if (same >= TTG_DEBOUNCE_SAMPLES && key != stable) {   /* 30ms 동안 같은 값 = 확정 */
            uint8_t was = stable;
            stable = key;
            /* 놓은 상태(0)에서 버튼 하나가 눌렸을 때만 1회 전달. 누르고 있는 동안은 없음 */
            if (was == 0u && key >= 1u && key <= 20u) {
                if (OSQPost(g_keyQ, (void *)(uintptr_t)key) != OS_ERR_NONE) { lock(); g_key_drops++; unlock(); }
                lock();
                if (g_keylog) { g_keylog_raw = raw; g_keylog_key = key; g_keylog_seq++; }
                unlock();
            }
        }
        OSTimeDly(MS2TICKS(TTG_KEY_PERIOD_MS));
    }
}

/* ================================================================== T3 Task_Scheduler */
static void Task_Scheduler(void *p)
{
    INT8U err;
    void *msg;
    (void)p;
    for (;;) {
        msg = OSQPend(g_schedQ, 0, &err);
        if (err != OS_ERR_NONE) continue;

        switch (MSG_TYPE(msg)) {
        case MSG_SKILL:                                         /* 신규 주문부터 적용 */
            lock();
            ttg_set_skill(&g_store, (uint8_t)MSG_VAL(msg));
            unlock();
            break;

        case MSG_DONE:                                          /* 앞 음료 완료 -> 다음 음료 */
            lock();
            (void)ttg_start_next(&g_store, g_vnow);
            unlock();
            flag(FLAG_ORDER);
            break;

        case MSG_CONFIRM: {                                     /* 최종 ENTER: 같은 시점으로 판정+등록 */
            uint32_t v = MSG_VAL(msg), i;
            uint8_t menu = (uint8_t)(v & 0x0Fu), variant = (uint8_t)((v >> 4) & 1u);
            uint8_t timed = (uint8_t)((v >> 5) & 1u), minutes = (uint8_t)((v >> 8) & 0xFFu);
            uint8_t no = 0, any = 0;
            uint32_t rx[TTG_MENU_COUNT];
            int r;
            lock();
            r = ttg_register(&g_store, menu, variant, timed, minutes, g_vnow, &no);
            if (r == TTG_REG_OK) (void)ttg_start_next(&g_store, g_vnow);   /* 직원이 비었으면 즉시 */
            for (i = 0; i < TTG_MENU_COUNT; i++) rx[i] = ttg_receive_ms(&g_store, (uint8_t)i, g_vnow);
            any = (uint8_t)ttg_any_menu_ok(rx, minutes);
            unlock();
            (void)OSMboxPost(g_replyMbox,
                (void *)(uintptr_t)(0x80000000u | (uint32_t)r | ((uint32_t)no << 8) | ((uint32_t)any << 16)));
            if (r == TTG_REG_OK) flag(FLAG_ORDER);
            break;
        }
        default:
            break;
        }
    }
}

/* ================================================================== T2 Task_Order */
static void Task_Order(void *p)
{
    INT8U err;
    void *msg;
    (void)p;
    for (;;) {
        msg = OSQPend(g_keyQ, MS2TICKS(20), &err);              /* 20ms마다 결과 화면 3초도 확인 */

        if (err == OS_ERR_NONE) {
            uint8_t key = (uint8_t)(uintptr_t)msg, act;
            lock();
            act = ttg_ui_key(&g_ui, key, g_receive,
                             (uint8_t)(g_store.order_count >= TTG_MAX_ORDERS), real_ms());
            unlock();

            if (act == UI_ACT_CONFIRM) {
                uint32_t v = (uint32_t)g_ui.menu | ((uint32_t)g_ui.variant << 4) |
                             ((uint32_t)g_ui.timed << 5) | ((uint32_t)g_ui.minutes << 8);
                void *reply;
                (void)OSMboxAccept(g_replyMbox);                    /* 지난 응답이 남아 있으면 버림 */
                (void)OSQPost(g_schedQ, MSG_MAKE(MSG_CONFIRM, v));
                reply = OSMboxPend(g_replyMbox, MS2TICKS(1000), &err);
                lock();
                if (err == OS_ERR_NONE) {
                    uint32_t rv = (uint32_t)(uintptr_t)reply;
                    ttg_ui_confirm_result(&g_ui, (int)(rv & 0xFFu), (uint8_t)((rv >> 8) & 0xFFu),
                                          (uint8_t)((rv >> 16) & 1u), real_ms());
                } else {
                    ttg_ui_confirm_result(&g_ui, TTG_REG_INVALID, 0u, 0u, real_ms());
                }
                unlock();
                act = UI_ACT_REDRAW;
            }
            if (act != UI_ACT_NONE) flag(FLAG_SCREEN);
        }

        lock();
        if (ttg_ui_tick(&g_ui, real_ms())) { unlock(); flag(FLAG_SCREEN); }
        else unlock();
    }
}

/* ================================================================== T4 Task_Estimator */
static void Task_Estimator(void *p)
{
    uint8_t m;
    (void)p;
    for (;;) {
        lock();
        for (m = 0; m < TTG_MENU_COUNT; m++) g_receive[m] = ttg_receive_ms(&g_store, m, g_vnow);
        unlock();
        OSTimeDly(MS2TICKS(100));
    }
}

/* ================================================================== T8 Task_Alert */
static void alert_out(uint8_t on)
{
    uint8_t i;
    for (i = 0; i < TTG_LED_COUNT; i++) { if (on) LED_ON(i); else LED_OFF(i); }
    if (on) GPIO_SetBits(TTG_BUZZER_PORT, TTG_BUZZER_PIN);
    else    GPIO_ResetBits(TTG_BUZZER_PORT, TTG_BUZZER_PIN);
}

static void Task_Alert(void *p)
{
    INT8U err;
    void *msg;
    (void)p;
    alert_out(0);
    for (;;) {
        msg = OSQPend(g_alertQ, 0, &err);                    /* 완료 주문번호 수신 */
        if (err != OS_ERR_NONE) continue;
        lock();
        g_alert_no    = (uint8_t)(uintptr_t)msg;
        g_alert_start = real_ms();                           /* 문자 LCD와 같은 시작 시점 */
        unlock();
        alert_out(1);
        flag(FLAG_ALERT);
        OSTimeDly(MS2TICKS(TTG_ALERT_MS));                   /* 이 Task만 기다린다. 제조·시계는 계속 */
        alert_out(0);
        lock();
        g_alert_no = 0u;
        unlock();
        flag(FLAG_ALERT);
    }
}

/* ================================================================== T7 Task_Display */
static uint8_t g_fb[TTG_GLCD_PAGES][TTG_GLCD_W];
static uint8_t g_fb_old[TTG_GLCD_PAGES][TTG_GLCD_W];
static char    g_lcd_old[2][17];

static void lcd_line(uint8_t row, const char *s)
{
    uint8_t i;
    LCD_command(row ? 0xC0 : 0x80);
    for (i = 0; i < 16u; i++) LCD_data((uint8_t)s[i]);
}

static void glcd_push(uint8_t force)
{
    uint8_t pg, x;
    for (pg = 0; pg < TTG_GLCD_PAGES; pg++) {
        if (!force && memcmp(g_fb[pg], g_fb_old[pg], TTG_GLCD_W) == 0) continue;
        /* GLCD 데이터선(PD0~7)과 부저(PD15)가 같은 포트라서, 한 페이지 전송 중에는
           다른 Task로 넘어가지 않게 잠근다(인터럽트는 그대로 동작). */
        OSSchedLock();
        GLCD_command((uint8_t)(0xB0 + pg));
        GLCD_command((uint8_t)(0x10 + (TTG_GLCD_COL_OFFSET >> 4)));
        GLCD_command((uint8_t)(0x00 + (TTG_GLCD_COL_OFFSET & 0x0F)));
        for (x = 0; x < TTG_GLCD_W; x++) GLCD_data(g_fb[pg][x]);
        OSSchedUnlock();
        memcpy(g_fb_old[pg], g_fb[pg], TTG_GLCD_W);
    }
}

static void Task_Display(void *p)
{
    static TTG_GlcdIn gin;
    static TTG_Store  st;
    INT8U err;
    uint8_t i, first = 1, alert_no;
    uint32_t vnow;
    char l1[17], l2[17];
    (void)p;

    /* 진행 막대용 사용자 문자 (CGRAM 1, 2번) */
    LCD_command(0x40 + 8);
    for (i = 0; i < 8u; i++) LCD_data(ttg_lcd_cgram[0][i]);
    for (i = 0; i < 8u; i++) LCD_data(ttg_lcd_cgram[1][i]);
    LCD_command(0x80);

    for (;;) {
        (void)OSFlagPend(g_flags, FLAG_ALL, OS_FLAG_WAIT_SET_ANY + OS_FLAG_CONSUME, MS2TICKS(100), &err);

        lock();                                            /* 짧게 복사만 하고 바로 놓는다 */
        gin.ui = g_ui;
        memcpy(gin.receive_ms, g_receive, sizeof(gin.receive_ms));
        gin.closed = (uint8_t)(g_store.order_count >= TTG_MAX_ORDERS);
        st = g_store;
        vnow = g_vnow;
        alert_no = g_alert_no;
        unlock();

        ttg_view_glcd(&gin, g_fb);
        glcd_push(first);

        ttg_view_lcd(&st, vnow, alert_no, l1, l2);
        if (first || memcmp(l1, g_lcd_old[0], 16)) { lcd_line(0, l1); memcpy(g_lcd_old[0], l1, 17); }
        if (first || memcmp(l2, g_lcd_old[1], 16)) { lcd_line(1, l2); memcpy(g_lcd_old[1], l2, 17); }
        first = 0;
    }
}

/* ================================================================== T9 Task_UART */
static void uart_putc(char c)
{
#if TTG_UART_USE_COMMRTOS
    (void)CommPutChar(COMM1, (INT8U)c, MS2TICKS(100));
#else
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) OSTimeDly(1);
    USART_SendData(USART1, (uint16_t)c);
#endif
}

static int uart_getc(void)                                 /* 없으면 -1 (최대 10ms 대기) */
{
#if TTG_UART_USE_COMMRTOS
    INT8U err, c = CommGetChar(COMM1, MS2TICKS(10), &err);
    return (err == COMM_NO_ERR) ? (int)c : -1;
#else
    if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == RESET) { OSTimeDly(1); return -1; }
    return (int)(USART_ReceiveData(USART1) & 0xFFu);
#endif
}

static void uart_puts(const char *s) { while (*s) uart_putc(*s++); }

static const char *skill_name(uint8_t pct)
{
    return pct == TTG_SKILL_HIGH ? "HIGH(0.8)" : pct == TTG_SKILL_MID ? "MID(1.0)" : "LOW(1.3)";
}

static void fmt_sec(char *b, uint32_t ms)                   /* 기계 ms -> "m:ss" */
{
    uint32_t s = (ms + 999u) / 1000u;
    sprintf(b, "%lu:%02lu", (unsigned long)(s / 60u), (unsigned long)(s % 60u));
}

static void cmd_status(void)
{
    static TTG_Store st;
    char b[96], t1[12], t2[12];
    const TTG_Order *o;
    uint32_t vnow;
    lock(); st = g_store; vnow = g_vnow; unlock();
    fmt_sec(t1, vnow);
    sprintf(b, "CLOCK %s (x6)  SKILL %s\r\n", t1, skill_name(st.skill_pct)); uart_puts(b);
    sprintf(b, "ACCEPTED %u/10  DONE %lu  ACTIVE %u\r\n", (unsigned)st.order_count,
            (unsigned long)st.done_count, (unsigned)ttg_active_count(&st)); uart_puts(b);
    o = ttg_making_order(&st);
    if (o) {
        fmt_sec(t1, ttg_remaining_ms(o, vnow));
        fmt_sec(t2, ttg_existing_wait_ms(&st, vnow));
        sprintf(b, "MAKING %03u %s  LEFT %s  QUEUE WAIT %s\r\n", (unsigned)o->no, ttg_menu_en(o->menu), t1, t2);
    } else {
        sprintf(b, "NO ORDER\r\n");
    }
    uart_puts(b);
}

static void cmd_queue(void)
{
    static TTG_Store st;
    static const char *const sn[3] = { "WAITING", "MAKING ", "READY  " };
    char b[96], t1[12], t2[12];
    uint32_t vnow;
    uint8_t i;
    lock(); st = g_store; vnow = g_vnow; unlock();
    if (st.order_count == 0u) { uart_puts("QUEUE EMPTY\r\n"); return; }
    for (i = 0; i < st.order_count; i++) {
        const TTG_Order *o = &st.orders[i];
        fmt_sec(t1, o->make_ms);
        fmt_sec(t2, ttg_remaining_ms(o, vnow));
        sprintf(b, "%03u %s %-10s %-11s %s MAKE %s LEFT %s%s\r\n", (unsigned)o->no, sn[o->state % 3u],
                ttg_menu_en(o->menu), ttg_variant_en(o->menu, o->variant), skill_name(o->skill_pct),
                t1, t2, o->timed ? " TIMED" : "");
        uart_puts(b);
    }
}

static void cmd_stat(void)
{
    static const char *const names[10] = { "Clock", "Kitchen", "Input", "Scheduler", "Order",
                                           "Estimator", "Alert", "Display", "UART", "Monitor" };
    static const uint16_t sizes[10] = { TTG_STK_SIZE, TTG_STK_SIZE, TTG_STK_SIZE, TTG_STK_SIZE, TTG_STK_SIZE,
                                        TTG_STK_SIZE, TTG_STK_SIZE, TTG_STK_SIZE_BIG, TTG_STK_SIZE_BIG, TTG_STK_SIZE };
    char b[80];
    uint32_t used[10], ctx, drops;
    uint8_t i;
    lock(); memcpy(used, g_stk_used, sizeof(used)); ctx = g_ctx_per_sec; drops = g_key_drops; unlock();
    sprintf(b, "uC/OS-II V%u.%02u  TASKS %u (APP 10)  CPU %u%%  CTX/S %lu  KEY DROP %lu\r\n",
            (unsigned)(OSVersion() / TTG_OS_VER_DIV), (unsigned)((OSVersion() * 100u / TTG_OS_VER_DIV) % 100u),
            (unsigned)OSTaskCtr,
            (unsigned)OSCPUUsage, (unsigned long)ctx, (unsigned long)drops);
    uart_puts(b);
    for (i = 0; i < 10u; i++) {
        sprintf(b, "  T%-2u %-9s PRIO %2u  STACK %4lu/%u bytes\r\n", (unsigned)(i + 1u), names[i],
                (unsigned)(TTG_PRIO_CLOCK + i), (unsigned long)(used[i] * TTG_STK_USED_UNIT),
                (unsigned)sizes[i] * (unsigned)sizeof(OS_STK));
        uart_puts(b);
    }
}

static void handle_line(char *s)
{
    char *e = s + strlen(s);
    while (e > s && e[-1] == ' ') *--e = '\0';             /* 끝 공백 제거 */
    for (e = s; *e; e++) if (*e >= 'a' && *e <= 'z') *e = (char)(*e - 32);   /* 대문자로 */

    if (!strcmp(s, "HELP") || !strcmp(s, "?")) {
        uart_puts("SKILL HIGH|MID|LOW : staff skill (new orders only)\r\n"
                  "STATUS | QUEUE | STAT | SW | KEYLOG ON|OFF\r\n");
    } else if (!strncmp(s, "SKILL ", 6)) {
        uint8_t pct = !strcmp(s + 6, "HIGH") ? TTG_SKILL_HIGH : !strcmp(s + 6, "MID") ? TTG_SKILL_MID
                    : !strcmp(s + 6, "LOW") ? TTG_SKILL_LOW : 0u;
        if (pct) {
            (void)OSQPost(g_schedQ, MSG_MAKE(MSG_SKILL, pct));
            uart_puts("OK SKILL "); uart_puts(skill_name(pct)); uart_puts(" (new orders)\r\n");
        } else {
            uart_puts("ERR use SKILL HIGH, SKILL MID or SKILL LOW\r\n");
        }
    } else if (!strcmp(s, "STATUS")) {
        cmd_status();
    } else if (!strcmp(s, "QUEUE")) {
        cmd_queue();
    } else if (!strcmp(s, "STAT")) {
        cmd_stat();
    } else if (!strcmp(s, "SW")) {
        char b[48];
        sprintf(b, "SW1(PC6)=%s SW2(PC7)=%s\r\n",
                read_level(TTG_SW1_PORT, TTG_SW1_PIN) == TTG_SW_ON_LEVEL ? "ON" : "OFF",
                read_level(TTG_SW2_PORT, TTG_SW2_PIN) == TTG_SW_ON_LEVEL ? "ON" : "OFF");
        uart_puts(b);
    } else if (!strcmp(s, "KEYLOG ON") || !strcmp(s, "KEYLOG OFF")) {
        lock(); g_keylog = (uint8_t)(s[8] == 'N'); unlock();
        uart_puts(g_keylog ? "KEYLOG ON\r\n" : "KEYLOG OFF\r\n");
    } else if (*s) {
        uart_puts("ERR unknown command, type HELP\r\n");
    }
}

static void Task_UART(void *p)
{
    char line[40];
    uint8_t n = 0, seen = 0, raw, key, seq, on;
    int c;
    (void)p;
    uart_puts("\r\nTIME TO GO kiosk ready. type HELP\r\n");
    for (;;) {
        c = uart_getc();
        if (c == '\r' || c == '\n') {
            if (n) { uart_puts("\r\n"); line[n] = '\0'; handle_line(line); n = 0; }
        } else if ((c == 8 || c == 127) && n) {
            n--;
        } else if (c >= 32 && c < 127 && n < sizeof(line) - 1u) {
            line[n++] = (char)c;
            uart_putc((char)c);                            /* 입력 확인용 에코 */
        }

        lock(); on = g_keylog; seq = g_keylog_seq; raw = g_keylog_raw; key = g_keylog_key; unlock();
        if (on && seq != seen) {
            char b[32];
            if (raw == 255u) sprintf(b, "KEY S%u\r\n", (unsigned)key);
            else             sprintf(b, "KEY RAW %u -> S%u\r\n", (unsigned)raw, (unsigned)key);
            uart_puts(b);
        }
        seen = seq;
    }
}

/* ================================================================== T10 Task_Monitor */
static void Task_Monitor(void *p)
{
    static const INT8U prios[10] = { TTG_PRIO_CLOCK, TTG_PRIO_KITCHEN, TTG_PRIO_INPUT, TTG_PRIO_SCHEDULER,
                                     TTG_PRIO_ORDER, TTG_PRIO_ESTIMATOR, TTG_PRIO_ALERT, TTG_PRIO_DISPLAY,
                                     TTG_PRIO_UART, TTG_PRIO_MONITOR };
#if OS_CRITICAL_METHOD == 3u
    OS_CPU_SR cpu_sr = 0u;
#endif
    OS_STK_DATA sd;
    uint32_t ctx, used[10];
    uint8_t i;
    (void)p;
    for (;;) {
        OSTimeDly(MS2TICKS(1000));
        OS_ENTER_CRITICAL();
        ctx = OSCtxSwCtr;                                  /* 1초 동안의 문맥 전환 횟수 */
        OSCtxSwCtr = 0u;
        OS_EXIT_CRITICAL();
        for (i = 0; i < 10u; i++) used[i] = (OSTaskStkChk(prios[i], &sd) == OS_ERR_NONE) ? sd.OSUsed : 0u;
        lock();
        g_ctx_per_sec = ctx;
        memcpy(g_stk_used, used, sizeof(used));
        unlock();
    }
}

/* ================================================================== 시작 */
static void create(void (*task)(void *), OS_STK *stk, INT32U size, INT8U prio)
{
    (void)OSTaskCreateExt(task, (void *)0, &stk[size - 1u], prio, prio, &stk[0], size,
                          (void *)0, OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
}

static void Task_Start(void *p)
{
#if OS_CRITICAL_METHOD == 3u
    OS_CPU_SR cpu_sr = 0u;
#endif
    INT8U err;
    (void)p;

    OS_ENTER_CRITICAL();
    SysTick_Configuration();                               /* 1ms 시스템 틱 (수업 BSP) */
    OS_EXIT_CRITICAL();
    OSStatInit();                                          /* CPU 사용률 측정 준비 */
#if TTG_UART_USE_COMMRTOS
    CommInit();
#endif

    g_mutex     = OSMutexCreate(TTG_PRIO_MUTEX_PIP, &err);
    g_keyQ      = OSQCreate(&g_keyQTbl[0], 16);
    g_schedQ    = OSQCreate(&g_schedQTbl[0], 16);
    g_alertQ    = OSQCreate(&g_alertQTbl[0], TTG_MAX_ORDERS);
    g_replyMbox = OSMboxCreate((void *)0);
    g_clockSem  = OSSemCreate(0);
    g_flags     = OSFlagCreate(0, &err);
    if (!g_mutex || !g_keyQ || !g_schedQ || !g_alertQ || !g_replyMbox || !g_clockSem || !g_flags) {
        LCD_string(0x80, (uint8_t *)"RTOS OBJ ERROR  ");    /* os_cfg.h 개수 설정 확인 */
        for (;;) OSTimeDly(1000);
    }

    ttg_store_init(&g_store, TTG_SKILL_MID);               /* Input이 스위치 값으로 곧 바꿈 */
    ttg_ui_init(&g_ui);
    g_t0_ticks = real_ms();

    create(Task_Clock,     StkClock,     TTG_STK_SIZE,     TTG_PRIO_CLOCK);
    create(Task_Kitchen,   StkKitchen,   TTG_STK_SIZE,     TTG_PRIO_KITCHEN);
    create(Task_Input,     StkInput,     TTG_STK_SIZE,     TTG_PRIO_INPUT);
    create(Task_Scheduler, StkScheduler, TTG_STK_SIZE,     TTG_PRIO_SCHEDULER);
    create(Task_Order,     StkOrder,     TTG_STK_SIZE,     TTG_PRIO_ORDER);
    create(Task_Estimator, StkEstimator, TTG_STK_SIZE,     TTG_PRIO_ESTIMATOR);
    create(Task_Alert,     StkAlert,     TTG_STK_SIZE,     TTG_PRIO_ALERT);
    create(Task_Display,   StkDisplay,   TTG_STK_SIZE_BIG, TTG_PRIO_DISPLAY);
    create(Task_UART,      StkUART,      TTG_STK_SIZE_BIG, TTG_PRIO_UART);
    create(Task_Monitor,   StkMonitor,   TTG_STK_SIZE,     TTG_PRIO_MONITOR);

    for (;;) OSTimeDlyHMSM(0, 0, 1, 0);
}

int main(void)
{
    BSP_Init();
    DelayMS(300);
    GLCD_init();
    GLCD_clear();
    LCD_initialize();
    LCD_string(0x80, (uint8_t *)"TIME TO GO      ");
    LCD_string(0xC0, (uint8_t *)"STARTING...     ");
    GPIO_ResetBits(TTG_BUZZER_PORT, TTG_BUZZER_PIN);

    OSInit();
    (void)OSTaskCreateExt(Task_Start, (void *)0, &StkStart[TTG_STK_SIZE - 1u], TTG_PRIO_START,
                          TTG_PRIO_START, &StkStart[0], TTG_STK_SIZE, (void *)0,
                          OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
    OSStart();
    return 0;
}
