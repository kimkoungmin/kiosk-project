/*
 * startup_gcc.c - GCC 검증 빌드용 시작 코드 (IAR 프로젝트에서는 쓰지 않음)
 */
#include "includes.h"

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
extern int main(void);

void Reset_Handler(void)
{
    uint32_t *src = &_sidata, *dst;
    for (dst = &_sdata; dst < &_edata;) *dst++ = *src++;
    for (dst = &_sbss; dst < &_ebss;) *dst++ = 0u;
    (void)main();
    for (;;) { }
}

static void Default_Handler(void) { for (;;) { } }
#define D Default_Handler

#pragma GCC diagnostic ignored "-Woverride-init"
__attribute__((section(".isr_vector"), used))
static void (*const vectors[16 + 60])(void) = {
    (void (*)(void))(uintptr_t)&_estack, Reset_Handler,
    D, D, D, D, D, 0, 0, 0, 0, D, D, 0,
    OS_CPU_PendSVHandler, OS_CPU_SysTickHandler,
    [16 ... 16 + 59] = D,
    [16 + 37] = USART1_IRQHandler,
};

/* newlib-nano가 요구하는 최소 함수 (sprintf만 사용) */
void *_sbrk(int incr) { (void)incr; return (void *)-1; }
