#ifndef TTG_BOARD_INCLUDES_H
#define TTG_BOARD_INCLUDES_H
#include <stdint.h>
#include <math.h>
#include <stdio.h>
typedef unsigned char U08;
typedef unsigned short U16;
typedef unsigned int U32;
typedef signed int S32;
typedef struct {volatile uint32_t CRL,CRH,IDR,ODR,BSRR,BRR,LCKR;} GPIO_TypeDef;
#define GPIOC ((GPIO_TypeDef*)0x40011000u)
#define GPIOD ((GPIO_TypeDef*)0x40011400u)
#define GPIO_SetBits(g,p) ((g)->BSRR=(p))
#define GPIO_ResetBits(g,p) ((g)->BRR=(p))
#define GPIO_Pin_10 (1u<<10)
#define GPIO_Pin_11 (1u<<11)
#define GPIO_Pin_12 (1u<<12)
#define GPIO_Pin_13 (1u<<13)
#define GPIO_Pin_14 (1u<<14)
#define GPIO_Pin_15 (1u<<15)
void Delay_us(uint32_t us);
void Delay_ms(uint32_t ms);
void DelayUS(uint16_t us);
void DelayMS(uint16_t ms);
uint32_t pcf8574Write(uint8_t data);
void GLCD_command(uint8_t c);
void GLCD_data(uint8_t c);
void GLCD_init(void);
void GLCD_clear(void);
void GLCD_string(uint8_t x,uint8_t y,uint8_t *s);
void LCD_initialize(void);
void LCD_command(uint8_t c);
void LCD_data(uint8_t c);
#endif
