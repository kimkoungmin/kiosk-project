/* PC 문법 검사용 가짜 includes.h (수업 프로젝트의 includes.h 대신). 보드 빌드에는 쓰지 않는다. */
#ifndef STUB_INCLUDES_H
#define STUB_INCLUDES_H
#include <stdint.h>
typedef uint8_t INT8U; typedef uint16_t INT16U; typedef uint32_t INT32U; typedef uint32_t OS_STK;
typedef uint32_t OS_CPU_SR; typedef uint16_t OS_FLAGS; typedef uint8_t BOOLEAN;
typedef struct os_event OS_EVENT; typedef struct os_flag_grp OS_FLAG_GRP;
typedef struct { INT32U OSFree, OSUsed; } OS_STK_DATA;
#define OS_TICKS_PER_SEC 1000u
#define OS_VERSION 286u
#define OS_CRITICAL_METHOD 3u
#define OS_MAX_QS 4u
#define OS_MUTEX_EN 1u
#define OS_FLAG_EN 1u
#define OS_Q_EN 1u
#define OS_MBOX_EN 1u
#define OS_SEM_EN 1u
#define OS_TASK_CREATE_EXT_EN 1u
#define OS_NO_ERR 0u
#define OS_FLAG_SET 1u
#define OS_FLAG_WAIT_SET_ANY 2u
#define OS_FLAG_CONSUME 0x80u
#define OS_TASK_OPT_STK_CHK 1u
#define OS_TASK_OPT_STK_CLR 2u
#define OS_ENTER_CRITICAL() (cpu_sr = 0u)
#define OS_EXIT_CRITICAL() ((void)cpu_sr)
extern INT32U OSCtxSwCtr; extern INT8U OSCPUUsage; extern INT8U OSTaskCtr;
void OSInit(void); void OSStart(void); void OSStatInit(void); INT32U OSTimeGet(void); INT16U OSVersion(void);
void OSTimeDly(INT16U t); INT8U OSTimeDlyHMSM(INT8U h, INT8U m, INT8U s, INT16U ms);
void OSSchedLock(void); void OSSchedUnlock(void);
INT8U OSTaskCreateExt(void (*t)(void *), void *pd, OS_STK *ptos, INT8U prio, INT16U id, OS_STK *pbos, INT32U sz, void *pext, INT16U opt);
INT8U OSTaskStkChk(INT8U prio, OS_STK_DATA *d);
OS_EVENT *OSMutexCreate(INT8U prio, INT8U *err); void OSMutexPend(OS_EVENT *e, INT16U to, INT8U *err); INT8U OSMutexPost(OS_EVENT *e);
OS_EVENT *OSQCreate(void **start, INT16U size); void *OSQPend(OS_EVENT *e, INT16U to, INT8U *err); INT8U OSQPost(OS_EVENT *e, void *m);
OS_EVENT *OSMboxCreate(void *m); void *OSMboxPend(OS_EVENT *e, INT16U to, INT8U *err); INT8U OSMboxPost(OS_EVENT *e, void *m); void *OSMboxAccept(OS_EVENT *e);
OS_EVENT *OSSemCreate(INT16U c); void OSSemPend(OS_EVENT *e, INT16U to, INT8U *err); INT8U OSSemPost(OS_EVENT *e);
OS_FLAG_GRP *OSFlagCreate(OS_FLAGS f, INT8U *err); OS_FLAGS OSFlagPend(OS_FLAG_GRP *g, OS_FLAGS f, INT8U wt, INT16U to, INT8U *err);
OS_FLAGS OSFlagPost(OS_FLAG_GRP *g, OS_FLAGS f, INT8U opt, INT8U *err);
typedef struct { volatile uint32_t CRL, CRH, IDR, ODR, BSRR, BRR, LCKR; } GPIO_TypeDef;
extern GPIO_TypeDef *GPIOC, *GPIOD, *GPIOE;
#define GPIO_Pin_4 0x0010u
#define GPIO_Pin_5 0x0020u
#define GPIO_Pin_6 0x0040u
#define GPIO_Pin_7 0x0080u
#define GPIO_Pin_10 0x0400u
#define GPIO_Pin_11 0x0800u
#define GPIO_Pin_15 0x8000u
uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *g, uint16_t p); void GPIO_SetBits(GPIO_TypeDef *g, uint16_t p); void GPIO_ResetBits(GPIO_TypeDef *g, uint16_t p);
typedef struct usart USART_TypeDef; extern USART_TypeDef *USART1;
typedef enum { RESET = 0, SET = 1 } FlagStatus;
#define USART_FLAG_TXE 0x80u
#define USART_FLAG_RXNE 0x20u
FlagStatus USART_GetFlagStatus(USART_TypeDef *u, uint16_t f); void USART_SendData(USART_TypeDef *u, uint16_t d); uint16_t USART_ReceiveData(USART_TypeDef *u);
void BSP_Init(void); void DelayMS(uint16_t ms); void Delay_us(uint32_t us); void SysTick_Configuration(void);
void LED_ON(uint8_t l); void LED_OFF(uint8_t l);
void GLCD_init(void); void GLCD_clear(void);
void LCD_initialize(void); void LCD_command(uint8_t c); void LCD_data(uint8_t d); void LCD_string(uint8_t c, uint8_t *s);
#define COMM1 1u
#define COMM_NO_ERR 0u
void CommInit(void); INT8U CommGetChar(INT8U ch, INT16U to, INT8U *err); INT8U CommPutChar(INT8U ch, INT8U c, INT16U to);
#endif
