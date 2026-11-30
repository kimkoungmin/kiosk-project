/*
 * bsp.c - 클럭, GPIO, 지연, LED, 시스템 틱
 * 핀 배치는 수업 BSP_evm2.c의 GPIO_Configuration()과 같다.
 */
#include "includes.h"

uint32_t SystemCoreClock = 8000000u;

/* GPIO 한 핀의 모드 설정 (CNF+MODE 4비트) */
#define MODE_OUT_PP   0x3u     /* 범용 출력 Push-Pull 50MHz   */
#define MODE_OUT_OD   0x7u     /* 범용 출력 Open-Drain 50MHz  */
#define MODE_AF_PP    0xBu     /* 대체 기능 Push-Pull 50MHz   */
#define MODE_IN_FLOAT 0x4u     /* 입력 (플로팅)               */

static void pin_mode(GPIO_TypeDef *g, uint8_t pin, uint32_t mode)
{
    volatile uint32_t *reg = (pin < 8u) ? &g->CRL : &g->CRH;
    uint32_t sh = (uint32_t)(pin & 7u) * 4u;
    *reg = (*reg & ~(0xFu << sh)) | (mode << sh);
}

static void pins_mode(GPIO_TypeDef *g, uint16_t mask, uint32_t mode)
{
    uint8_t i;
    for (i = 0; i < 16u; i++) if (mask & (1u << i)) pin_mode(g, i, mode);
}

/* 외부 8MHz 크리스털 x9 = 72MHz. 크리스털이 응답하지 않으면 내부 8MHz/2 x16 = 64MHz */
static void clock_init(void)
{
    uint32_t n;
    RCC_CR |= (1u << 16);                                  /* HSE ON */
    for (n = 0; n < 200000u && !(RCC_CR & (1u << 17)); n++) { }
    FLASH_ACR = 0x12u;                                     /* 프리페치 + 2 wait state */
    if (RCC_CR & (1u << 17)) {
        RCC_CFGR = (7u << 18) | (1u << 16) | (4u << 8);    /* PLL x9, HSE, APB1 /2 */
        SystemCoreClock = 72000000u;
    } else {
        RCC_CR &= ~(1u << 16);
        RCC_CFGR = (14u << 18) | (4u << 8);                /* PLL x16, HSI/2, APB1 /2 */
        SystemCoreClock = 64000000u;
    }
    RCC_CR |= (1u << 24);                                  /* PLL ON */
    for (n = 0; n < 200000u && !(RCC_CR & (1u << 25)); n++) { }
    if (!(RCC_CR & (1u << 25))) {                          /* PLL 실패: 내부 8MHz 그대로 동작 */
        SystemCoreClock = 8000000u;
        return;
    }
    RCC_CFGR = (RCC_CFGR & ~3u) | 2u;                      /* 시스템 클럭 = PLL */
    for (n = 0; n < 200000u && ((RCC_CFGR >> 2) & 3u) != 2u; n++) { }
}

void BSP_Init(void)
{
    clock_init();
    RCC_APB2ENR |= (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5) | (1u << 6) | (1u << 14);
                   /* AFIO, GPIOA~E, USART1 */

    SCB_DEMCR |= (1u << 24);                               /* 마이크로초 지연용 사이클 카운터 */
    DWT_CYCCNT = 0u;
    DWT_CTRL  |= 1u;

    pin_mode(GPIOA, 8, MODE_OUT_PP);
    pin_mode(GPIOA, 9, MODE_AF_PP);                        /* USART1 TX */
    pin_mode(GPIOA, 10, MODE_IN_FLOAT);                    /* USART1 RX */
    GPIOB->BSRR = GPIO_Pin_6 | GPIO_Pin_7;                 /* I2C 대기 상태 = HIGH */
    pins_mode(GPIOB, GPIO_Pin_6 | GPIO_Pin_7, MODE_OUT_OD);/* 문자 LCD I2C (소프트웨어) */
    GPIOC->BSRR = 0xF800u;                                 /* GLCD CS/RESET/A0/WR/RD = HIGH */
    pins_mode(GPIOC, 0xFC00u, MODE_OUT_PP);                /* PC10~15 GLCD 제어 */
    GPIOD->BRR = GPIO_Pin_15;                              /* 부저 OFF */
    pins_mode(GPIOD, 0xE3FFu, MODE_OUT_PP);                /* PD0~9, PD13~15 (GLCD 데이터, 부저) */
    GPIOE->BRR = 0x0FF0u;                                  /* 키 행 LOW, LED OFF */
    pins_mode(GPIOE, 0x0FF0u, MODE_OUT_PP);                /* PE4~7 키 행, PE8~11 LED */
    /* PC6/PC7(SW1/SW2), PD10/PD11(S19/S20), PE0~3(키 열)은 리셋 기본값인 입력 그대로 */

    USART1->BRR = (SystemCoreClock + 4800u) / 9600u;       /* 9600bps */
    USART1->CR1 = (1u << 13) | (1u << 3) | (1u << 2);      /* UE, TE, RE */
}

void SysTick_Configuration(void)
{
    OS_CPU_SysTickInitFreq(SystemCoreClock);               /* OS_TICKS_PER_SEC(1000) = 1ms */
}

void Delay_us(uint32_t us)
{
    uint32_t start = DWT_CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000u);
    while ((uint32_t)(DWT_CYCCNT - start) < cycles) { }
}

void Delay_ms(uint32_t ms) { while (ms--) Delay_us(1000u); }
void DelayUS(uint16_t us)  { Delay_us(us); }
void DelayMS(uint16_t ms)  { Delay_ms(ms); }

void LED_ON(uint8_t led)     { if (led < 4u) GPIOE->BSRR = (uint32_t)GPIO_Pin_8 << led; }
void LED_OFF(uint8_t led)    { if (led < 4u) GPIOE->BRR  = (uint32_t)GPIO_Pin_8 << led; }
void LED_TOGGLE(uint8_t led) { if (led < 4u) { if (GPIOE->ODR & ((uint32_t)GPIO_Pin_8 << led)) LED_OFF(led); else LED_ON(led); } }
