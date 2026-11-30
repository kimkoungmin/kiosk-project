/*
 * comm.c - USART1 송수신 (수업 5.13 COMMRTOS와 같은 함수 이름과 동작)
 * 수신: 인터럽트가 링 버퍼에 넣고 세마포어로 알림
 * 송신: 링 버퍼에 넣으면 TXE 인터럽트가 하나씩 보냄
 */
#include "includes.h"

#define RX_SIZE 64u
#define TX_SIZE 256u

static uint8_t  rx_buf[RX_SIZE], tx_buf[TX_SIZE];
static uint16_t rx_in, rx_out, tx_in, tx_out, tx_count;
static OS_EVENT *rx_sem, *tx_sem;

#define CR1_RXNEIE (1u << 5)
#define CR1_TXEIE  (1u << 7)

void CommInit(void)
{
    rx_in = rx_out = tx_in = tx_out = tx_count = 0u;
    rx_sem = OSSemCreate(0);
    tx_sem = OSSemCreate(TX_SIZE);
    (void)USART1->SR; (void)USART1->DR;                    /* 남은 플래그 정리 */
    NVIC_IPR_BYTE(37) = 0x80u;                             /* USART1 우선순위 8 (커널 사용 가능) */
    NVIC_ISER1 = 1u << (37u - 32u);
    USART1->CR1 |= CR1_RXNEIE;
}

INT8U CommGetChar(INT8U ch, INT16U to, INT8U *err)
{
#if OS_CRITICAL_METHOD == 3u
    OS_CPU_SR cpu_sr = 0u;
#endif
    INT8U oserr, c;
    if (ch != COMM1) { *err = COMM_BAD_CH; return 0u; }
    OSSemPend(rx_sem, to, &oserr);
    if (oserr != OS_ERR_NONE) { *err = COMM_RX_TIMEOUT; return 0u; }
    OS_ENTER_CRITICAL();
    c = rx_buf[rx_out];
    rx_out = (uint16_t)((rx_out + 1u) % RX_SIZE);
    OS_EXIT_CRITICAL();
    *err = COMM_NO_ERR;
    return c;
}

INT8U CommPutChar(INT8U ch, INT8U c, INT16U to)
{
#if OS_CRITICAL_METHOD == 3u
    OS_CPU_SR cpu_sr = 0u;
#endif
    INT8U oserr;
    if (ch != COMM1) return COMM_BAD_CH;
    OSSemPend(tx_sem, to, &oserr);                         /* 버퍼에 빈칸이 생길 때까지 */
    if (oserr != OS_ERR_NONE) return COMM_TX_TIMEOUT;
    OS_ENTER_CRITICAL();
    tx_buf[tx_in] = c;
    tx_in = (uint16_t)((tx_in + 1u) % TX_SIZE);
    tx_count++;
    USART1->CR1 |= CR1_TXEIE;
    OS_EXIT_CRITICAL();
    return COMM_NO_ERR;
}

void USART1_IRQHandler(void)
{
    uint32_t sr;
    OSIntEnter();
    sr = USART1->SR;
    if (sr & 0x2Fu) {                                      /* 수신 데이터 또는 오류(ORE/NE/FE/PE) */
        uint8_t c = (uint8_t)USART1->DR;                   /* DR을 읽어야 플래그가 지워진다 */
        if ((sr & 0x20u) && !(sr & 0x0Fu)) {
            uint16_t next = (uint16_t)((rx_in + 1u) % RX_SIZE);
            if (next != rx_out) {                          /* 버퍼가 꽉 차면 버림 */
                rx_buf[rx_in] = c;
                rx_in = next;
                (void)OSSemPost(rx_sem);
            }
        }
    }
    if ((USART1->CR1 & CR1_TXEIE) && (sr & 0x80u)) {
        if (tx_count) {
            USART1->DR = tx_buf[tx_out];
            tx_out = (uint16_t)((tx_out + 1u) % TX_SIZE);
            tx_count--;
            (void)OSSemPost(tx_sem);
        } else {
            USART1->CR1 &= ~CR1_TXEIE;
        }
    }
    OSIntExit();
}
