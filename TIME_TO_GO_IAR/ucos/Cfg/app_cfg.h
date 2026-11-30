/* app_cfg.h - uC/OS-II Cortex-M3 포트 설정 */
#ifndef APP_CFG_H
#define APP_CFG_H

/* NVIC 우선순위 4비트(STM32F1). 우선순위 값 4~15인 인터럽트만 커널 함수를 부를 수 있다.
   USART1은 8로 설정한다(bsp/comm.c). */
#define CPU_CFG_KA_IPL_BOUNDARY   4u
#define CPU_CFG_NVIC_PRIO_BITS    4u

#endif
