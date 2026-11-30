#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "board_config.h"
static uint32_t regs[2048];
#define R32(a) regs[((unsigned)(a)>>2)&2047]
#define CFG_ADDR 0x10000000u
static uintptr_t gpio(unsigned p){return 0x40010800u+(p/16)*0x400u;}
static unsigned active_row=255,active_col=255;
static unsigned pin_read(unsigned p){unsigned row=(R32(0x40011810)>>20)&15;if(p>=64&&p<=67)return active_row<4&&row==(1u<<active_row)&&p-64==active_col;return 1;}
static void delay_us(unsigned u){(void)u;}
static void Delay_ms(unsigned u){(void)u;}
static void GLCD_command(unsigned u){(void)u;}
static void GLCD_string(unsigned a,unsigned b,uint8_t *s){(void)a;(void)b;(void)s;}
static void LCD_command(unsigned u){(void)u;}
static void LCD_data(unsigned u){(void)u;}
static void GLCD_clear(void){}
static void GLCD_data(unsigned u){(void)u;}
static void ttg_setup_ko(uint8_t *p,const char *a){(void)a;memset(p,0,1024);}
#include "calibration.inc"
int main(void){unsigned r,c,i;uint32_t *h=mmap((void*)CFG_ADDR,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);uint8_t *v=(uint8_t*)(h+2);assert(h!=(void*)-1);
 for(r=0;r<4;r++)for(c=0;c<4;c++){active_row=r;active_col=c;assert(raw_matrix()==r*4+c);}
 active_row=255;assert(raw_matrix()==255);
 R32(gpio(39))=8u<<28;
 for(i=0;i<16;i++)v[i]=18-i;
 v[16]=39;v[17]=0;h[0]=CFG_MAGIC;h[1]=config_crc(v);load_config();assert(calibrated&&sw2_pin==39&&keymap[0]==18&&keymap[15]==3);
 calibrated=0;v[0]^=1;load_config();assert(!calibrated);v[0]^=1;
 v[1]=v[0];h[1]=config_crc(v);load_config();assert(!calibrated);v[1]=17;
 v[16]=38;h[1]=config_crc(v);load_config();assert(!calibrated);
 v[16]=39;h[1]=config_crc(v);R32(gpio(39))=2u<<28;load_config();assert(!calibrated);
 puts("PASS: 16 matrix positions, no key, saved mapping, checksum corruption, duplicates, SW1 exclusion, output-pin rejection");return 0;
}
