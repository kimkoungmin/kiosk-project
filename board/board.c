#include "platform.h"
#include "includes.h"
#include "ttg_graphics.h"
#include "board_config.h"
#include <string.h>
#include "ucos_ii.h"
#define R32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define R8(a) (*(volatile uint8_t *)(uintptr_t)(a))
#define RCC 0x40021000u
#define UART1 0x40013800u
static volatile uint16_t rx_head,rx_tail;
static uint8_t rx[256];
volatile uint32_t uart_rx_drops;
static uintptr_t gpio(unsigned p){return 0x40010800u+(p/16u)*0x400u;}
void pin_mode(unsigned p,unsigned mode){uintptr_t a;unsigned shift;if(p>=80)return;a=gpio(p)+(p%16>=8?4:0);shift=(p%8)*4;R32(a)=(R32(a)&~(15u<<shift))|(mode<<shift);}
void pin_write(unsigned p,unsigned high){if(p<80)R32(gpio(p)+16)=1u<<((p%16)+(high?0:16));}
unsigned pin_read(unsigned p){return p>=80?1u:((R32(gpio(p)+8)>>(p%16))&1u);}
void delay_us(unsigned us){uint32_t start=R32(0xE0001004);while((uint32_t)(R32(0xE0001004)-start)<us*8u){__asm volatile("nop");}}
/* IRQ stores bytes only: it makes no OS calls and works before OSStart. */
void USART1_IRQHandler(void){uint32_t status=R32(UART1);if(status&0x2Fu){uint8_t c=(uint8_t)R32(UART1+4);if(status&0x0Fu){uart_rx_drops++;return;}if(status&(1u<<5)){uint16_t next=(rx_head+1u)&255u;if(next==rx_tail)uart_rx_drops++;else{rx[rx_head]=c;__asm volatile("dmb":::"memory");rx_head=next;}}}}
int uart_get(void){unsigned c;if(rx_tail==rx_head)return -1;c=rx[rx_tail];rx_tail=(rx_tail+1u)&255u;return (int)c;}
void uart_write(const char *s){while(*s){while(!(R32(UART1)&(1u<<7)))OSTimeDly(1);R32(UART1+4)=(uint8_t)*s++;}}

void Delay_us(uint32_t us){delay_us(us);}
void Delay_ms(uint32_t ms){while(ms--)delay_us(1000);}
void DelayUS(uint16_t us){delay_us(us);}
void DelayMS(uint16_t ms){Delay_ms(ms);}
/* PCF8574 address is 0x70 (8-bit wire address) in original BSP_evm2.c. */
static unsigned scl_high(void){unsigned n=1000;pin_write(22,1);while(!pin_read(22)&&--n)delay_us(1);return n!=0;}
static void stop_i2c(void){pin_write(23,0);delay_us(5);scl_high();delay_us(5);pin_write(23,1);delay_us(5);}
static unsigned byte_i2c(unsigned v){unsigned i,ack;for(i=0;i<8;i++){pin_write(23,v&128);delay_us(5);if(!scl_high())return 0;delay_us(5);pin_write(22,0);v<<=1;}pin_write(23,1);delay_us(5);if(!scl_high())return 0;delay_us(5);ack=!pin_read(23);pin_write(22,0);return ack;}
volatile uint32_t lcd_i2c_errors;
uint32_t pcf8574Write(uint8_t data){unsigned ok;pin_write(23,1);if(!scl_high()){lcd_i2c_errors++;return 1;}delay_us(5);pin_write(23,0);delay_us(5);pin_write(22,0);ok=byte_i2c(0x70);if(ok)ok=byte_i2c(data);stop_i2c();if(!ok)lcd_i2c_errors++;return !ok;}
#include "calibration.inc"
void board_init(void){unsigned i;
 R32(RCC)|=1;while(!(R32(RCC)&2)){}R32(RCC+4)&=~3u;while(R32(RCC+4)&12u){}R32(RCC+4)=0;R32(0x40022000)=0;
 R32(RCC+0x18)|=(1u<<14)|0x7du;
 R32(0xE000EDFC)|=1u<<24;R32(0xE0001004)=0;R32(0xE0001000)|=1;
 for(i=0;i<8;i++)pin_mode(48+i,2); /* GLCD D0..7 = PD0..7 */
 for(i=10;i<=15;i++){pin_write(32+i,1);pin_mode(32+i,2);}
 pin_write(63,0);pin_mode(63,2); /* buzzer PD15 */
 for(i=72;i<=75;i++){pin_write(i,0);pin_mode(i,2);}
 for(i=68;i<=71;i++){pin_write(i,1);pin_mode(i,2);}
 for(i=64;i<=67;i++)pin_mode(i,4); /* original active-HIGH column reads */
 pin_mode(58,4);pin_mode(59,4);pin_mode(38,4);
 /* Unassigned input candidates only: pull-ups prevent floating-noise learning. */
 for(i=37;i<=41;i++)if(i!=38){pin_write(i,1);pin_mode(i,8);}
 pin_write(60,1);pin_mode(60,8);
 if(TTG_SW2_PIN<80)pin_mode(TTG_SW2_PIN,4);
 pin_write(22,1);pin_write(23,1);pin_mode(22,6);pin_mode(23,6);
 for(i=0;i<9;i++){pin_write(22,0);delay_us(5);scl_high();delay_us(5);}stop_i2c();
 pin_write(9,1);pin_mode(9,0xB);pin_mode(10,4);
 R32(UART1+8)=(8000000u+4800)/9600;R32(UART1+12)=(1u<<13)|(1u<<3)|(1u<<2)|(1u<<5);
 R8(0xE000E400+37)=0x80;R32(0xE000E104)=1u<<5;
 Delay_ms(50);GLCD_init();LCD_initialize();
 LCD_command(0x40);for(i=0;i<8;i++)LCD_data(31); /* solid progress cell */
 calibration();
}
unsigned board_key(void){unsigned r=raw_matrix(),a=!pin_read(58),b=!pin_read(59);if(a+b+(r<16)!=1)return 0;return a?19:b?20:keymap[r];}
unsigned board_skill(void){unsigned n=!pin_read(38);if(sw2_pin<80)n+=!pin_read(sw2_pin);return n==2?80:n?100:130;}
void board_os_start(void){OS_CPU_SysTickInitFreq(8000000u);}
void board_alarm(unsigned on,unsigned risk){unsigned i;(void)risk;pin_write(63,on);for(i=72;i<=75;i++)pin_write(i,on);}
void board_frame(const TTG_Frame *f){static uint8_t pixels[1024],old[1024];static char lcd[2][17];static unsigned valid;unsigned p,x;
 ttg_render(f,pixels);for(p=0;p<8;p++)if(!valid||memcmp(old+p*128,pixels+p*128,128)){GLCD_command(0xB0+p);GLCD_command(0x10);GLCD_command(4);for(x=0;x<128;x++)GLCD_data(pixels[p*128+x]);}
 memcpy(old,pixels,1024);
 for(p=0;p<2;p++)if(!valid||memcmp(lcd[p],f->lcd[p],16)){LCD_command(p?0xC0:0x80);for(x=0;x<16;x++){unsigned ch=x<strlen(f->lcd[p])?(unsigned char)f->lcd[p][x]:' ';if(p==1&&ch=='#')ch=0;else if(p==1&&ch=='-')ch=' ';LCD_data(ch);}memcpy(lcd[p],f->lcd[p],17);}
 valid=1;
}
