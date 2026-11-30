#ifndef BOARD_PROFILE_H
#define BOARD_PROFILE_H
/* Pin encoding: PA0=0, PB0=16, PC0=32, PD0=48, PE0=64. */
#define PIN_NONE 255u
#define PIN_A(n) (n)
#define PIN_B(n) (16u+(n))
#define PIN_C(n) (32u+(n))
#define PIN_D(n) (48u+(n))
#define PIN_E(n) (64u+(n))
/* Confirmed in course PDF: PD15 high activates buzzer. */
#define BUZZER_PIN PIN_D(15)
/* STM32 USART1 default mapping; board connector routing is unverified. */
#define UART_BAUD 9600u
/* Do not invent the board wiring. NONE means this physical device is disabled.
 * UART SCREEN and KEY 1..20 remain fully available with this profile.
 * For onboard displays/keys, fill the actual pin mapping and controller below.
 */
#define SW1_PIN PIN_C(6) /* course PDF 5.9 */
#define SW2_PIN PIN_NONE /* wiring not present in supplied files */
#define LED_ACTIVE_LOW 1
#define LED_PINS {PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE}
#define DIRECT_KEY_PINS {PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE}
#define MATRIX_ROWS 4
#define MATRIX_COLS 4
#define MATRIX_ROW_PINS {PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE}
#define MATRIX_COL_PINS {PIN_NONE,PIN_NONE,PIN_NONE,PIN_NONE}
/* Software row-major order, NOT a claim about the photographed PCB wiring. */
#define MATRIX_KEYS {{1,2,3,4},{5,6,7,8},{9,10,11,12},{13,14,15,16}}
/* Optional ST7565-compatible 4-wire serial 128x64 module.
 * Controller and routing must match before enabling. */
#define GLCD_ENABLED 0
#define GLCD_CS PIN_NONE
#define GLCD_CLK PIN_NONE
#define GLCD_DATA PIN_NONE
#define GLCD_A0 PIN_NONE
#define GLCD_RESET PIN_NONE
#define GLCD_COLUMN_OFFSET 0
/* Optional HD44780 + PCF8574 I2C backpack, P0=RS P1=RW P2=E
 * P3=backlight P4..P7=D4..D7. Not confirmed for the built-in character LCD. */
#define LCD_ENABLED 0
#define LCD_SCL PIN_NONE
#define LCD_SDA PIN_NONE
#define LCD_I2C_ADDRESS 0x27
#endif
