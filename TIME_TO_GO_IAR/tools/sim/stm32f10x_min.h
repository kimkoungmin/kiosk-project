/*
 * 에뮬레이터(QEMU mps2-an385) 검증용 가짜 GPIO 헤더. 실제 보드 빌드에는 쓰지 않는다.
 * GPIO는 RAM 구조체이고, 핀 쓰기는 sim_bsp.c가 버튼 매트릭스 입력값(IDR)을 다시 계산한다.
 */
#ifndef STM32F10X_MIN_H
#define STM32F10X_MIN_H
#include <stdint.h>

typedef struct { volatile uint32_t CRL, CRH, IDR, ODR, BSRR, BRR, LCKR; } GPIO_TypeDef;
extern GPIO_TypeDef sim_gpio[5];
#define GPIOA (&sim_gpio[0])
#define GPIOB (&sim_gpio[1])
#define GPIOC (&sim_gpio[2])
#define GPIOD (&sim_gpio[3])
#define GPIOE (&sim_gpio[4])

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

void    GPIO_SetBits(GPIO_TypeDef *g, uint16_t pin);
void    GPIO_ResetBits(GPIO_TypeDef *g, uint16_t pin);
uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *g, uint16_t pin);
#endif
