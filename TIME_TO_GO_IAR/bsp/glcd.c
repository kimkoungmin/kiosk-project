/*
 * glcd.c - GLCD PE12864 드라이버
 * 초기화 명령 순서는 수업 PE12864_drv_5x7eng.c와 같다.
 * 데이터선(PD0~7)은 BSRR 한 번으로 바꿔 같은 포트의 부저(PD15)를 건드리지 않는다.
 */
#include "includes.h"

#define GLCD_BL   GPIO_Pin_10
#define GLCD_CS   GPIO_Pin_11
#define GLCD_RST  GPIO_Pin_12
#define GLCD_A0   GPIO_Pin_13
#define GLCD_WR   GPIO_Pin_14
#define GLCD_RD   GPIO_Pin_15

static void glcd_write(uint8_t value, uint8_t is_data)
{
    if (is_data) GPIOC->BSRR = GLCD_A0; else GPIOC->BRR = GLCD_A0;
    GPIOC->BRR = GLCD_CS;
    GPIOC->BRR = GLCD_WR;
    Delay_us(1);
    GPIOD->BSRR = (0xFFu << 16) | value;      /* PD0~7만 한 번에 변경 */
    Delay_us(1);
    GPIOC->BSRR = GLCD_WR;
    GPIOC->BSRR = GLCD_CS;
    Delay_us(10);
}

void GLCD_command(uint8_t command) { glcd_write(command, 0u); }
void GLCD_data(uint8_t data)       { glcd_write(data, 1u); }

void GLCD_clear(void)
{
    uint8_t page, col;
    for (page = 0; page < 8u; page++) {
        GLCD_command((uint8_t)(0xB0 + page));
        GLCD_command(0x10);
        GLCD_command(0x00);
        for (col = 0; col < 132u; col++) GLCD_data(0x00);
    }
}

void GLCD_init(void)
{
    GPIOC->BSRR = GLCD_BL | GLCD_RD | GLCD_WR | GLCD_CS;   /* 백라이트 ON */
    GPIOC->BRR = GLCD_RST;  Delay_ms(1);
    GPIOC->BSRR = GLCD_RST; Delay_ms(10);
    GLCD_command(0xA2);     /* 1/9 bias           */
    GLCD_command(0xA1);     /* ADC reverse        */
    GLCD_command(0xC0);     /* COM normal         */
    GLCD_command(0x23);     /* V0 저항비          */
    GLCD_command(0x81);     /* 명암 설정 모드     */
    GLCD_command(0x29);     /* 명암 값            */
    GLCD_command(0x2F);     /* 전원 ON            */
    GLCD_command(0xA6);     /* 정상 표시          */
    GLCD_command(0xAF);     /* 표시 ON            */
    GLCD_command(0xA4);     /* 전체 점등 해제     */
    Delay_ms(10);
    GLCD_clear();
}
