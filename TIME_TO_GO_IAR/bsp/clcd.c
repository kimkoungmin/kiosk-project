/*
 * clcd.c - 문자 LCD 16x2 (HD44780 + PCF8574 I2C 확장칩)
 * LCD 명령 순서는 수업 I2C_LCD_drv.c와 같다. PCF8574 주소 0x70 (수업 BSP와 같음).
 * I2C는 하드웨어 대신 PB6/PB7 소프트웨어 방식(약 100kHz)으로 보낸다: 버스가 멈춰도 무한 대기하지 않는다.
 */
#include "includes.h"

#define PCF8574_ADDRESS 0x70u
#define SCL GPIO_Pin_6
#define SDA GPIO_Pin_7

static uint8_t lcd_data = 0x00u, lcd_control = 0x08u;    /* 0x08 = 백라이트 */

static void scl(int h) { if (h) GPIOB->BSRR = SCL; else GPIOB->BRR = SCL; Delay_us(5); }
static void sda(int h) { if (h) GPIOB->BSRR = SDA; else GPIOB->BRR = SDA; }

static int i2c_byte(uint8_t v)
{
    uint8_t i;
    int ack;
    for (i = 0; i < 8u; i++) { sda(v & 0x80u); scl(1); scl(0); v = (uint8_t)(v << 1); }
    sda(1); scl(1);
    ack = (GPIOB->IDR & SDA) == 0u;
    scl(0);
    return ack;
}

uint32_t pcf8574Write(uint8_t data)
{
    int ok;
    sda(1); scl(1); sda(0); Delay_us(5); scl(0);          /* START */
    ok = i2c_byte(PCF8574_ADDRESS) && i2c_byte(data);
    sda(0); scl(1); sda(1); Delay_us(5);                   /* STOP  */
    return ok ? 0u : 1u;
}

static void pulse(void)
{
    pcf8574Write(lcd_data | lcd_control);           DelayUS(1);
    lcd_control |= 0x04u;  pcf8574Write(lcd_data | lcd_control); DelayUS(1);   /* E = 1 */
    lcd_control &= ~0x04u; pcf8574Write(lcd_data | lcd_control); DelayUS(1);   /* E = 0 */
}

static void write_byte(uint8_t value, uint8_t rs)
{
    lcd_control &= ~0x04u;
    if (rs) lcd_control |= 0x01u; else lcd_control &= ~0x01u;
    lcd_data = value & 0xF0u;          pulse();
    lcd_data = (uint8_t)(value << 4);  pulse();
    DelayUS(100);
}

static void command_8bit(uint8_t command)       /* 초기화용: 상위 4비트만 */
{
    lcd_control &= ~0x05u;
    lcd_data = command & 0xF0u;
    pulse();
    DelayUS(100);
}

void LCD_command(uint8_t command) { write_byte(command, 0u); if (command < 4u) DelayMS(2); }
void LCD_data(uint8_t data)       { write_byte(data, 1u); }

void LCD_initialize(void)
{
    DelayMS(20);
    command_8bit(0x30); DelayMS(10);
    command_8bit(0x30); DelayMS(1);
    command_8bit(0x30); DelayMS(1);
    command_8bit(0x20);
    LCD_command(0x28);      /* 4비트, 2줄, 5x7 */
    LCD_command(0x0C);      /* 표시 ON, 커서 OFF */
    LCD_command(0x06);      /* 오른쪽으로 진행 */
    LCD_command(0x01);      /* 화면 지우기 */
}

void LCD_string(uint8_t command, uint8_t *string)
{
    LCD_command(command);
    while (*string) LCD_data(*string++);
}
