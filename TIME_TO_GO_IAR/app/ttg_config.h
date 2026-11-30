/*
 * ttg_config.h - 보드에 맞춰 바꿀 수 있는 값 모음
 * 실습 보드에서 다르게 동작하면 이 파일만 고친다.
 */
#ifndef TTG_CONFIG_H
#define TTG_CONFIG_H

/* ------------------------------------------------------------------ 버튼 */
/*
 * 4x4 키 매트릭스(S3~S18) 스캔 코드 -> S번호 표.
 * 스캔 코드 = 행 x 4 + 열  (수업 KEY.C KeyDecode()와 같은 계산)
 *   행: PE4~PE7 (선택한 행만 LOW), 열: PE0~PE3 (1 = 눌림)
 * 보드에서 UART "KEYLOG ON"을 보내고 버튼을 눌러 보면 "RAW n -> Sxx"가 출력된다.
 * 다르게 나오면 아래 표의 순서를 바꾼다.
 */
#define TTG_KEYMAP  { 3, 4, 5, 6,  7, 8, 9, 10,  11, 12, 13, 14,  15, 16, 17, 18 }

/* S19, S20: 매트릭스가 아닌 단독 입력 (LOW = 눌림). S19 = PD10 (수업 5.6 예제) */
#define TTG_S19_PORT        GPIOD
#define TTG_S19_PIN         GPIO_Pin_10
#define TTG_S20_PORT        GPIOD
#define TTG_S20_PIN         GPIO_Pin_11        /* KEY.C SHIFT2 입력. 보드에서 확인 */

#define TTG_KEY_PERIOD_MS   10u                /* 버튼 읽기 주기                     */
#define TTG_DEBOUNCE_SAMPLES 4u                /* 4번 연속 같음 = 30ms 안정 (10ms x 3) */

/* ------------------------------------------------------------------ 숙련도 스위치 */
/* SW1 = PC6 (수업 5.9 예제, LOW = ON). SW2는 PC7로 가정: UART "SW"로 확인 */
#define TTG_SW1_PORT        GPIOC
#define TTG_SW1_PIN         GPIO_Pin_6
#define TTG_SW2_PORT        GPIOC
#define TTG_SW2_PIN         GPIO_Pin_7
#define TTG_SW_ON_LEVEL     0u                 /* ON일 때 읽히는 값 */

/* ------------------------------------------------------------------ 출력 장치 */
#define TTG_BUZZER_PORT     GPIOD              /* 부저 PD15, HIGH = 울림 */
#define TTG_BUZZER_PIN      GPIO_Pin_15
#define TTG_LED_COUNT       4u                 /* LED0~LED3 모두 점등 */
#define TTG_ALERT_MS        3000u              /* PICK UP·LED·부저 현실 3초 */
#define TTG_GLCD_COL_OFFSET 4u                 /* 수업 드라이버 Axis_xy()와 같은 열 보정 */

/* ------------------------------------------------------------------ UART */
/*
 * 1 = 수업 5.13 COMMRTOS (CommInit/CommGetChar/CommPutChar, USART1 인터럽트) 사용
 * 0 = USART1 레지스터를 직접 폴링 (stm32f10x_it.c의 USART1 수신 인터럽트가 꺼져 있어야 함)
 */
#ifndef TTG_UART_USE_COMMRTOS
#define TTG_UART_USE_COMMRTOS 1
#endif

/* ------------------------------------------------------------------ RTOS */
/* 숫자가 작을수록 높은 우선순위. 10~19 = 응용 Task 10개 */
#define TTG_PRIO_START      4u
#define TTG_PRIO_MUTEX_PIP  5u                 /* 뮤텍스 우선순위 상속용 (비워 둠) */
#define TTG_PRIO_CLOCK      10u
#define TTG_PRIO_KITCHEN    11u
#define TTG_PRIO_INPUT      12u
#define TTG_PRIO_SCHEDULER  13u
#define TTG_PRIO_ORDER      14u
#define TTG_PRIO_ESTIMATOR  15u
#define TTG_PRIO_ALERT      16u
#define TTG_PRIO_DISPLAY    17u
#define TTG_PRIO_UART       18u
#define TTG_PRIO_MONITOR    19u

#define TTG_STK_SIZE        512u               /* OS_STK 단위 (Cortex-M3: 4바이트) */
#define TTG_STK_SIZE_BIG    768u               /* Display, UART (sprintf 사용) */

#endif
