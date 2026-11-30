#include "platform.h"
#include "board_profile.h"
#include "ucos_ii.h"
#define R32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define R8(a) (*(volatile uint8_t *)(uintptr_t)(a))
#define RCC 0x40021000u
#define UART1 0x40013800u
static const uint8_t leds[4]=LED_PINS, keys[20]=DIRECT_KEY_PINS;
static const uint8_t rows[MATRIX_ROWS]=MATRIX_ROW_PINS,cols[MATRIX_COLS]=MATRIX_COL_PINS;
static const uint8_t matrix[MATRIX_ROWS][MATRIX_COLS]=MATRIX_KEYS;
static volatile uint16_t rx_head,rx_tail;
static uint8_t rx[256];
volatile uint32_t uart_rx_drops;
static uintptr_t gpio(unsigned p){return 0x40010800u+(p/16u)*0x400u;}
void pin_mode(unsigned p,unsigned mode){uintptr_t a;unsigned shift;if(p>=80)return;a=gpio(p)+(p%16>=8?4:0);shift=(p%8)*4;R32(a)=(R32(a)&~(15u<<shift))|(mode<<shift);}
void pin_write(unsigned p,unsigned high){if(p<80)R32(gpio(p)+16)=1u<<((p%16)+(high?0:16));}
unsigned pin_read(unsigned p){return p>=80?1u:((R32(gpio(p)+8)>>(p%16))&1u);}
void delay_us(unsigned us){uint32_t start=R32(0xE0001004);while((uint32_t)(R32(0xE0001004)-start)<us*8u){__asm volatile("nop");}}
void board_init(void){unsigned i;
    /* Use reset HSI 8MHz: no guessed external crystal frequency. */
    R32(RCC)|=1;while(!(R32(RCC)&2)){}
    R32(RCC+4)&=~3u;while((R32(RCC+4)&12u)!=0){}
    R32(RCC+4)=0;R32(0x40022000)=0;
    R32(RCC+0x18)|=(1u<<14)|0x7du;
    R32(0xE000EDFC)|=1u<<24;R32(0xE0001004)=0;R32(0xE0001000)|=1;
    pin_write(BUZZER_PIN,0);pin_mode(BUZZER_PIN,2);
    for(i=0;i<4;i++){pin_write(leds[i],LED_ACTIVE_LOW);pin_mode(leds[i],2);}
    for(i=0;i<20;i++){pin_write(keys[i],1);pin_mode(keys[i],8);}
    for(i=0;i<MATRIX_ROWS;i++){pin_write(rows[i],1);pin_mode(rows[i],6);}
    for(i=0;i<MATRIX_COLS;i++){pin_write(cols[i],1);pin_mode(cols[i],8);}
    pin_write(PIN_A(9),1);pin_mode(PIN_A(9),0xB);pin_mode(PIN_A(10),4);
    R32(UART1+8)=(8000000u+UART_BAUD/2)/UART_BAUD;
    R32(UART1+12)=(1u<<13)|(1u<<3)|(1u<<2)|(1u<<5);
    R8(0xE000E400+37)=0x80;R32(0xE000E104)=1u<<5;
    pin_write(SW1_PIN,1);pin_mode(SW1_PIN,8);pin_write(SW2_PIN,1);pin_mode(SW2_PIN,8);
    displays_init();
}
/* IRQ stores bytes only: it makes no OS calls and works before OSStart. */
void USART1_IRQHandler(void){uint32_t status=R32(UART1);if(status&0x2Fu){uint8_t c=(uint8_t)R32(UART1+4);if(status&0x0Fu){uart_rx_drops++;return;}if(status&(1u<<5)){uint16_t next=(rx_head+1u)&255u;if(next==rx_tail)uart_rx_drops++;else{rx[rx_head]=c;__asm volatile("dmb":::"memory");rx_head=next;}}}}
int uart_get(void){unsigned c;if(rx_tail==rx_head)return -1;c=rx[rx_tail];rx_tail=(rx_tail+1u)&255u;return (int)c;}
void uart_write(const char *s){while(*s){while(!(R32(UART1)&(1u<<7)))OSTimeDly(1);R32(UART1+4)=(uint8_t)*s++;}}
unsigned board_key(void){unsigned i,j,k=0,n=0;
    for(i=0;i<20;i++)if(keys[i]!=PIN_NONE && !pin_read(keys[i])){k=i+1;n++;}
    for(i=0;i<MATRIX_ROWS;i++)if(rows[i]!=PIN_NONE){
        pin_write(rows[i],0);delay_us(5);
        for(j=0;j<MATRIX_COLS;j++)if(cols[j]!=PIN_NONE && !pin_read(cols[j])){k=matrix[i][j];n++;}
        pin_write(rows[i],1);
    }return n==1?k:0;
}
void board_frame(const TTG_Frame *f){displays_frame(f);}
void board_alarm(unsigned on,unsigned risk){unsigned i;pin_write(BUZZER_PIN,on);for(i=0;i<4;i++){unsigned active=i==3?on:i==risk;pin_write(leds[i],LED_ACTIVE_LOW?!active:active);}}

unsigned board_skill(void){unsigned n;if(SW1_PIN==PIN_NONE||SW2_PIN==PIN_NONE)return 130;n=(!pin_read(SW1_PIN))+(!pin_read(SW2_PIN));return n==2?80:n==1?100:130;}

void board_os_start(void){OS_CPU_SysTickInitFreq(8000000u);}
