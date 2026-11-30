/*
 * sim_bsp.c - QEMU mps2-an385(Cortex-M3) 검증용 가짜 보드. 실제 보드 빌드에는 쓰지 않는다.
 *  - UART0(CMSDK)로 앱의 관리자 명령을 그대로 주고받는다.
 *  - UART로 받은 특수 문자로 버튼을 누르고 화면을 덤프한다:
 *      "@NN"  : SNN 버튼을 150ms 동안 누름 (예: @19)
 *      "!"    : 문자 LCD 두 줄과 GLCD 화면을 텍스트로 출력
 *      "$"    : LED·부저 상태 출력
 */
#include "includes.h"
#include "ttg_config.h"

GPIO_TypeDef sim_gpio[5];
uint32_t SystemCoreClock = 25000000u;

#define UART_DATA  (*(volatile uint32_t *)0x40004000u)
#define UART_STATE (*(volatile uint32_t *)0x40004004u)
#define UART_CTRL  (*(volatile uint32_t *)0x40004008u)
#define UART_BAUD  (*(volatile uint32_t *)0x40004010u)

/* ---------------------------------------------------------------- 버튼 흉내 */
static const uint8_t keymap[16] = TTG_KEYMAP;
static volatile uint8_t  press_key;       /* 눌린 S번호, 0 = 없음 */
static volatile uint32_t press_until;

static void recompute_inputs(void)
{
    uint32_t cols = 0, r, c;
    uint8_t k = press_key;
    /* S19 = PD10, S20 = PD11 : LOW = 눌림 */
    sim_gpio[3].IDR = 0xFFFFu & ~((k == 19u ? (uint32_t)GPIO_Pin_10 : 0u) | (k == 20u ? (uint32_t)GPIO_Pin_11 : 0u));
    sim_gpio[2].IDR = 0xFFFFu;                     /* SW1, SW2 OFF (HIGH) */
    for (r = 0; r < 4u; r++) {
        if (sim_gpio[4].ODR & (1u << (4u + r))) continue;      /* LOW로 선택된 행만 */
        for (c = 0; c < 4u; c++) if (k && keymap[r * 4u + c] == k) cols |= 1u << c;
    }
    sim_gpio[4].IDR = cols;
}

void GPIO_SetBits(GPIO_TypeDef *g, uint16_t pin)   { g->ODR |= pin;  recompute_inputs(); }
void GPIO_ResetBits(GPIO_TypeDef *g, uint16_t pin) { g->ODR &= ~(uint32_t)pin; recompute_inputs(); }
uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *g, uint16_t pin)
{
    if (press_key && (int32_t)(OSTimeGet() - press_until) >= 0) { press_key = 0; recompute_inputs(); }
    return (uint8_t)((g->IDR & pin) ? 1u : 0u);
}

/* ---------------------------------------------------------------- 기본 */
void BSP_Init(void)
{
    UART_BAUD = 16u;
    UART_CTRL = 3u;                                /* TX, RX enable */
    recompute_inputs();
}
void SysTick_Configuration(void) { OS_CPU_SysTickInitFreq(SystemCoreClock); }
void Delay_us(uint32_t us) { (void)us; }
void Delay_ms(uint32_t ms) { (void)ms; }
void DelayUS(uint16_t us)  { (void)us; }
void DelayMS(uint16_t ms)  { (void)ms; }

static uint8_t leds;
void LED_ON(uint8_t l)     { leds |= (uint8_t)(1u << l); }
void LED_OFF(uint8_t l)    { leds &= (uint8_t)~(1u << l); }
void LED_TOGGLE(uint8_t l) { leds ^= (uint8_t)(1u << l); }

/* ---------------------------------------------------------------- GLCD 흉내 (8페이지 x 132열) */
static uint8_t glcd[8][132], g_page, g_col;
void GLCD_command(uint8_t c)
{
    if ((c & 0xF0u) == 0xB0u) g_page = c & 7u;
    else if ((c & 0xF0u) == 0x10u) g_col = (uint8_t)((g_col & 0x0Fu) | ((c & 0x0Fu) << 4));
    else if ((c & 0xF0u) == 0x00u) g_col = (uint8_t)((g_col & 0xF0u) | (c & 0x0Fu));
}
void GLCD_data(uint8_t d) { if (g_col < 132u) glcd[g_page][g_col] = d; g_col++; }
void GLCD_init(void)  { }
void GLCD_clear(void) { memset(glcd, 0, sizeof(glcd)); }

/* ---------------------------------------------------------------- 문자 LCD 흉내 */
static char lcd[2][17] = { "                ", "                " };
static uint8_t l_addr, l_cgram;
uint32_t pcf8574Write(uint8_t d) { (void)d; return 0; }
void LCD_command(uint8_t c)
{
    if (c & 0x80u) { l_addr = c & 0x7Fu; l_cgram = 0; }
    else if (c & 0x40u) l_cgram = 1;
}
void LCD_data(uint8_t d)
{
    if (l_cgram) return;
    if (l_addr < 16u) lcd[0][l_addr] = (char)d;
    else if (l_addr >= 0x40u && l_addr < 0x50u) lcd[1][l_addr - 0x40u] = (char)d;
    l_addr++;
}
void LCD_initialize(void) { }
void LCD_string(uint8_t c, uint8_t *s) { LCD_command(c); while (*s) LCD_data(*s++); }

/* ---------------------------------------------------------------- UART */
static void raw_putc(char c) { while (UART_STATE & 1u) { } UART_DATA = (uint8_t)c; }
static void raw_puts(const char *s) { while (*s) raw_putc(*s++); }

static void dump(void)
{
    int p, x, b;
    char line[140];
    raw_puts("\r\n[LCD1]");
    for (x = 0; x < 16; x++) raw_putc(lcd[0][x] == 1 ? '#' : lcd[0][x] == 2 ? '-' : lcd[0][x]);
    raw_puts("[/LCD1]\r\n[LCD2]");
    for (x = 0; x < 16; x++) raw_putc(lcd[1][x] == 1 ? '#' : lcd[1][x] == 2 ? '-' : lcd[1][x]);
    raw_puts("[/LCD2]\r\n[GLCD]\r\n");
    for (p = 0; p < 8; p++)
        for (b = 0; b < 8; b++) {
            for (x = 0; x < 128; x++) line[x] = (glcd[p][x + 4] >> b) & 1u ? '#' : '.';
            line[128] = 0;
            raw_puts(line); raw_puts("\r\n");
        }
    raw_puts("[/GLCD]\r\n");
}

static OS_EVENT *dummy;
void CommInit(void) { dummy = OSSemCreate(0); }

INT8U CommGetChar(INT8U ch, INT16U to, INT8U *err)
{
    static uint8_t state, d1;
    (void)ch;
    for (;;) {
        if (UART_STATE & 2u) {
            uint8_t c = (uint8_t)UART_DATA;
            if (state == 1u) { d1 = c; state = 2u; continue; }
            if (state == 2u) {
                state = 0;
                press_key = (uint8_t)((d1 - '0') * 10 + (c - '0'));
                press_until = OSTimeGet() + 150u;
                recompute_inputs();
                raw_puts("[KEY]\r\n");
                continue;
            }
            if (c == '@') { state = 1u; continue; }
            if (c == '!') { dump(); continue; }
            if (c == '$') { char b[48]; sprintf(b, "[OUT] LED=%x BUZ=%u\r\n", leds, (unsigned)((sim_gpio[3].ODR >> 15) & 1u)); raw_puts(b); continue; }
            *err = COMM_NO_ERR;
            return c;
        }
        if (to == 0u) { OSTimeDly(1); continue; }
        if (to-- <= 1u) break;
        OSTimeDly(1);
    }
    *err = COMM_RX_TIMEOUT;
    return 0;
}

INT8U CommPutChar(INT8U ch, INT8U c, INT16U to) { (void)ch; (void)to; raw_putc((char)c); return COMM_NO_ERR; }
void USART1_IRQHandler(void) { }
