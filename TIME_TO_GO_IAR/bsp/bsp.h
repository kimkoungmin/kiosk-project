/*
 * bsp.h - STM32-RTOS 실습 보드 지원 함수 (수업 BSP와 같은 이름)
 */
#ifndef BSP_H
#define BSP_H

#include <stdint.h>
#include "ucos_ii.h"

extern uint32_t SystemCoreClock;     /* 72MHz(외부 8MHz 크리스털) 또는 64MHz(내부 클럭 대체) */

void BSP_Init(void);                 /* 클럭, GPIO, USART1 초기화 */
void SysTick_Configuration(void);    /* uC/OS-II 1ms 틱 시작 */

void Delay_us(uint32_t us);
void Delay_ms(uint32_t ms);
void DelayUS(uint16_t us);
void DelayMS(uint16_t ms);

void LED_ON(uint8_t led);            /* LED0~3 = PE8~PE11, HIGH = 켜짐 */
void LED_OFF(uint8_t led);
void LED_TOGGLE(uint8_t led);

/* GLCD PE12864 (PD0~7 데이터, PC10~15 제어) */
void GLCD_command(uint8_t command);
void GLCD_data(uint8_t data);
void GLCD_init(void);
void GLCD_clear(void);

/* 문자 LCD 16x2 (PCF8574 I2C, PB6 SCL / PB7 SDA) */
uint32_t pcf8574Write(uint8_t data);
void LCD_command(uint8_t command);
void LCD_data(uint8_t data);
void LCD_initialize(void);
void LCD_string(uint8_t command, uint8_t *string);

/* USART1 9600 8N1 (수업 5.13 COMMRTOS와 같은 함수) */
#define COMM1            1u
#define COMM_NO_ERR      0u
#define COMM_RX_TIMEOUT  1u
#define COMM_TX_TIMEOUT  2u
#define COMM_BAD_CH      3u
void  CommInit(void);
INT8U CommGetChar(INT8U ch, INT16U to, INT8U *err);
INT8U CommPutChar(INT8U ch, INT8U c, INT16U to);
void  USART1_IRQHandler(void);

#endif
