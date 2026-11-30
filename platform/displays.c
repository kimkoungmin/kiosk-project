#include "platform.h"
#include "board_profile.h"
#include <string.h>
#include "ttg_graphics.h"
/* Optional physical-display drivers; no serial output is redirected through printf. */
#if GLCD_ENABLED
/* Compact 5x7 uppercase/digit font; five vertical columns per character. */
static void gb(unsigned v,unsigned data){unsigned b;pin_write(GLCD_A0,data);pin_write(GLCD_CS,0);for(b=0;b<8;b++){pin_write(GLCD_CLK,0);pin_write(GLCD_DATA,v&0x80);delay_us(1);pin_write(GLCD_CLK,1);delay_us(1);v<<=1;}pin_write(GLCD_CS,1);}
#endif
#if LCD_ENABLED
static void istart(void){pin_write(LCD_SDA,1);pin_write(LCD_SCL,1);delay_us(5);pin_write(LCD_SDA,0);delay_us(5);pin_write(LCD_SCL,0);}
static void istop(void){pin_write(LCD_SDA,0);pin_write(LCD_SCL,1);delay_us(5);pin_write(LCD_SDA,1);delay_us(5);}
static unsigned ibyte(unsigned v){unsigned i,ack;for(i=0;i<8;i++){pin_write(LCD_SDA,v&0x80);delay_us(5);pin_write(LCD_SCL,1);delay_us(5);pin_write(LCD_SCL,0);v<<=1;}pin_write(LCD_SDA,1);delay_us(5);pin_write(LCD_SCL,1);delay_us(5);ack=!pin_read(LCD_SDA);pin_write(LCD_SCL,0);return ack;}
static void expander(unsigned v){istart();if(ibyte(LCD_I2C_ADDRESS<<1))ibyte(v);istop();}
static void nibble(unsigned v,unsigned rs){v=(v<<4)|8|rs;expander(v);expander(v|4);delay_us(2);expander(v);delay_us(50);}
static void lb(unsigned v,unsigned rs){nibble(v>>4,rs);nibble(v&15,rs);}
static void lr(unsigned r,const char *s){unsigned i;lb(r?0xc0:0x80,0);for(i=0;i<16;i++)lb(*s?*s++:' ',1);}
#endif
void displays_init(void){
#if GLCD_ENABLED
 unsigned pins[]={GLCD_CS,GLCD_CLK,GLCD_DATA,GLCD_A0,GLCD_RESET},i;for(i=0;i<5;i++){pin_write(pins[i],1);pin_mode(pins[i],2);}pin_write(GLCD_RESET,0);delay_us(100);pin_write(GLCD_RESET,1);delay_us(10000);gb(0xa2,0);gb(0xa0,0);gb(0xc8,0);gb(0x2f,0);delay_us(10000);gb(0x26,0);gb(0x81,0);gb(0x20,0);gb(0x40,0);gb(0xa6,0);gb(0xaf,0);for(i=0;i<8;i++){unsigned x;gb(0xb0|i,0);gb(0x10|((GLCD_COLUMN_OFFSET>>4)&15),0);gb(GLCD_COLUMN_OFFSET&15,0);for(x=0;x<128;x++)gb(0,1);}
#endif
#if LCD_ENABLED
 pin_write(LCD_SCL,1);pin_write(LCD_SDA,1);pin_mode(LCD_SCL,6);pin_mode(LCD_SDA,6);delay_us(50000);nibble(3,0);delay_us(5000);nibble(3,0);delay_us(200);nibble(3,0);nibble(2,0);lb(0x28,0);lb(0x0c,0);lb(6,0);lb(1,0);delay_us(2000);
#endif
}
void displays_frame(const TTG_Frame *f){
#if GLCD_ENABLED || LCD_ENABLED
 static TTG_Frame old;static unsigned valid;unsigned i;
#endif
#if GLCD_ENABLED
 {static uint8_t pixels[1024],previous[1024];ttg_render(f,pixels);for(i=0;i<8;i++)if(!valid||memcmp(previous+i*128,pixels+i*128,128)){unsigned x;gb(0xb0|i,0);gb(0x10|((GLCD_COLUMN_OFFSET>>4)&15),0);gb(GLCD_COLUMN_OFFSET&15,0);for(x=0;x<128;x++)gb(pixels[i*128+x],1);}memcpy(previous,pixels,1024);}
#endif
#if LCD_ENABLED
 for(i=0;i<2;i++)if(!valid||strcmp(old.lcd[i],f->lcd[i]))lr(i,f->lcd[i]);
#endif
#if GLCD_ENABLED || LCD_ENABLED
 old=*f;valid=1;
#else
 (void)f;
#endif
}
