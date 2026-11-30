/*
 * startup_iar.c - STM32F103VE 인터럽트 벡터 표 (IAR EWARM 전용)
 * 리셋 후 IAR 기본 시작 코드(__iar_program_start)가 변수 초기화 후 main()을 부른다.
 */
#if defined(__ICCARM__)

#include "includes.h"

#pragma language = extended
#pragma section = "CSTACK"

extern void __iar_program_start(void);

typedef void (*isr_t)(void);
typedef union { isr_t fn; void *ptr; } vec_t;

static void Default_Handler(void) { for (;;) { } }    /* 예상하지 못한 인터럽트: 여기서 멈춤 */
static void HardFault_Handler(void) { for (;;) { } }  /* 디버거로 멈춰 보면 원인 확인 가능 */

#define D Default_Handler

__root const vec_t __vector_table[] @ ".intvec" = {
    { .ptr = __sfe("CSTACK") },
    { __iar_program_start },
    { D }, { HardFault_Handler }, { D }, { D }, { D },     /* NMI, HardFault, MemManage, BusFault, UsageFault */
    { 0 }, { 0 }, { 0 }, { 0 },
    { D }, { D }, { 0 },                                   /* SVC, DebugMon */
    { OS_CPU_PendSVHandler },                              /* PendSV : uC/OS-II 문맥 전환 */
    { OS_CPU_SysTickHandler },                             /* SysTick: uC/OS-II 1ms 틱   */
    /* IRQ 0 ~ 59 */
    { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D },   /*  0 ~  9 */
    { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D },   /* 10 ~ 19 */
    { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D },   /* 20 ~ 29 */
    { D }, { D }, { D }, { D }, { D }, { D }, { D },                        /* 30 ~ 36 */
    { USART1_IRQHandler },                                                  /* 37 USART1 */
    { D }, { D },                                                           /* 38 ~ 39 */
    { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D },   /* 40 ~ 49 */
    { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D }, { D },   /* 50 ~ 59 */
};

#endif
