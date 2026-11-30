/*
 * stm32f10x_min.h - 이 프로젝트에 필요한 STM32F103 레지스터만 정의한 헤더
 * (ST 표준 주변장치 라이브러리 없이 빌드하기 위해 직접 작성)
 * 함수 이름은 수업 코드에서 쓰던 GPIO_SetBits() 등과 같게 맞췄다.
 */
#ifndef STM32F10X_MIN_H
#define STM32F10X_MIN_H

#include <stdint.h>

typedef struct {
    volatile uint32_t CRL, CRH, IDR, ODR, BSRR, BRR, LCKR;
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
} USART_TypeDef;

#define GPIOA   ((GPIO_TypeDef *)0x40010800u)
#define GPIOB   ((GPIO_TypeDef *)0x40010C00u)
#define GPIOC   ((GPIO_TypeDef *)0x40011000u)
#define GPIOD   ((GPIO_TypeDef *)0x40011400u)
#define GPIOE   ((GPIO_TypeDef *)0x40011800u)
#define USART1  ((USART_TypeDef *)0x40013800u)

#define REG32(a) (*(volatile uint32_t *)(a))
#define RCC_CR       REG32(0x40021000u)
#define RCC_CFGR     REG32(0x40021004u)
#define RCC_APB2ENR  REG32(0x40021018u)
#define FLASH_ACR    REG32(0x40022000u)
#define DWT_CTRL     REG32(0xE0001000u)
#define DWT_CYCCNT   REG32(0xE0001004u)
#define SCB_DEMCR    REG32(0xE000EDFCu)
#define NVIC_ISER1   REG32(0xE000E104u)
#define NVIC_IPR_BYTE(n) (*(volatile uint8_t *)(0xE000E400u + (n)))

#define GPIO_Pin_0   ((uint16_t)0x0001)
#define GPIO_Pin_1   ((uint16_t)0x0002)
#define GPIO_Pin_2   ((uint16_t)0x0004)
#define GPIO_Pin_3   ((uint16_t)0x0008)
#define GPIO_Pin_4   ((uint16_t)0x0010)
#define GPIO_Pin_5   ((uint16_t)0x0020)
#define GPIO_Pin_6   ((uint16_t)0x0040)
#define GPIO_Pin_7   ((uint16_t)0x0080)
#define GPIO_Pin_8   ((uint16_t)0x0100)
#define GPIO_Pin_9   ((uint16_t)0x0200)
#define GPIO_Pin_10  ((uint16_t)0x0400)
#define GPIO_Pin_11  ((uint16_t)0x0800)
#define GPIO_Pin_12  ((uint16_t)0x1000)
#define GPIO_Pin_13  ((uint16_t)0x2000)
#define GPIO_Pin_14  ((uint16_t)0x4000)
#define GPIO_Pin_15  ((uint16_t)0x8000)

/* BSRR/BRR는 한 번에 쓰는 레지스터라 Task 사이에서도 안전하다 */
static inline void    GPIO_SetBits(GPIO_TypeDef *g, uint16_t pin)   { g->BSRR = pin; }
static inline void    GPIO_ResetBits(GPIO_TypeDef *g, uint16_t pin) { g->BRR = pin; }
static inline uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *g, uint16_t pin) { return (uint8_t)((g->IDR & pin) ? 1u : 0u); }

typedef enum { RESET = 0, SET = 1 } FlagStatus;
#define USART_FLAG_RXNE ((uint16_t)0x0020)
#define USART_FLAG_TXE  ((uint16_t)0x0080)
#define USART_FLAG_TC   ((uint16_t)0x0040)
static inline FlagStatus USART_GetFlagStatus(USART_TypeDef *u, uint16_t f) { return (u->SR & f) ? SET : RESET; }
static inline void       USART_SendData(USART_TypeDef *u, uint16_t d)      { u->DR = d & 0x1FFu; }
static inline uint16_t   USART_ReceiveData(USART_TypeDef *u)               { return (uint16_t)(u->DR & 0x1FFu); }

#endif
