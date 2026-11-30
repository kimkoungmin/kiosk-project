/* First-use physical-key/SW2 learning. Runs before OSStart, no RTOS calls.
 * Only input-configured GPIOs are sampled; no unknown output is driven.
 * Last 2 KiB flash page is reserved in the linker script. */
#ifndef CFG_ADDR
#define CFG_ADDR 0x0807F800u
#endif
#define CFG_MAGIC 0x54474B35u
static uint8_t keymap[16]=TTG_MATRIX_MAP;
static unsigned sw2_pin=TTG_SW2_PIN;
static unsigned calibrated;
static unsigned raw_matrix(void){unsigned r,c,n=0,key=255;
 for(r=0;r<4;r++){R32(0x40011810)=(0xF0u&~(1u<<(r+4)))|(1u<<(r+20));delay_us(5);
 for(c=0;c<4;c++)if(pin_read(64+c)){key=r*4+c;n++;}}
 R32(0x40011810)=0xF0;return n==1?key:255;
}
static void setup_text(const char *a,const char *b){static uint8_t pixels[1024];unsigned p,x;(void)b;
 ttg_setup_ko(pixels,a);for(p=0;p<8;p++){GLCD_command(0xB0+p);GLCD_command(0x10);GLCD_command(4);for(x=0;x<128;x++)GLCD_data(pixels[p*128+x]);}
 LCD_command(0x80);for(x=0;x<16;x++)LCD_data(x<strlen(a)?a[x]:' ');
}
static unsigned sw2_candidate(unsigned p){return p==37||p==39||p==40||p==41||p==60;}
static unsigned config_crc(const uint8_t *v){unsigned i,c=0xA713;for(i=0;i<18;i++)c=(c*33u)^v[i];return c;}
static unsigned input_pin(unsigned p){unsigned mode=(R32(gpio(p)+(p%16>=8?4:0))>>((p%8)*4))&15;return mode==4||mode==8;}
static void load_config(void){const uint32_t *h=(const uint32_t*)CFG_ADDR;const uint8_t *v=(const uint8_t*)(CFG_ADDR+8);unsigned i,seen=0;
 if(h[0]!=CFG_MAGIC||h[1]!=config_crc(v)||!sw2_candidate(v[16])||!input_pin(v[16]))return;
 for(i=0;i<16;i++){if(v[i]<3||v[i]>18||seen&(1u<<(v[i]-3)))return;seen|=1u<<(v[i]-3);}
 memcpy(keymap,v,16);sw2_pin=v[16];calibrated=1;
}
static unsigned flash_wait(void){unsigned n=2000000;while((R32(0x4002200C)&1u)&&--n){}return n&&!(R32(0x4002200C)&0x14u);}
static unsigned save_config(const uint8_t *map,unsigned pin){union{uint32_t w[7];uint8_t b[28];}v;unsigned i,ok;
 memset(&v,0,sizeof(v));v.w[0]=CFG_MAGIC;memcpy(v.b+8,map,16);v.b[24]=pin;v.w[1]=config_crc(v.b+8);
 R32(0x40022004)=0x45670123;R32(0x40022004)=0xCDEF89AB;R32(0x4002200C)=0x34;
 R32(0x40022010)=2;R32(0x40022014)=CFG_ADDR;R32(0x40022010)=0x42;ok=flash_wait();R32(0x40022010)=0;
 /* Write magic LAST: interrupted programming never produces an accepted record. */
 for(i=4;ok&&i<32;i+=2){unsigned off=i%28;uint16_t half=(uint16_t)(v.b[off]|((uint16_t)v.b[off+1]<<8));R32(0x40022010)=1;*(volatile uint16_t*)(uintptr_t)(CFG_ADDR+off)=half;ok=flash_wait();R32(0x40022010)=0;}
 R32(0x40022010)=0x80;return ok&&!memcmp((void*)CFG_ADDR,v.b,28);
}
static void calibration(void){uint8_t map[16];unsigned s,raw,last=255,stable=0,used=0,p,base[80],changed,found;
 load_config();if(calibrated&&pin_read(58))return;
 setup_text("PRESS S3 THEN S4      ","S20 SKIPS SETUP       ");
 while(!pin_read(58)||!pin_read(59)){Delay_ms(10);}
 for(s=3;s<=18;s++){
  char line[24];snprintf(line,sizeof(line),"PRESS S%-2u           ",s);setup_text(line,"RELEASE AFTER PRESS  ");last=255;stable=0;
  for(;;){if(!pin_read(59))return;raw=raw_matrix();if(raw!=last){last=raw;stable=0;}else if(stable<3)stable++;if(raw<16&&stable==3&&!(used&(1u<<raw)))break;Delay_ms(10);}
  map[raw]=s;used|=1u<<raw;
  stable=0;while(stable<4){if(raw_matrix()==255)stable++;else stable=0;Delay_ms(10);}
 }
 /* Snapshot only GPIO inputs left by known BSP wiring. SW1, UART RX, keypad
    columns and S19/S20 are excluded. A single stable transition identifies SW2. */
 for(p=0;p<80;p++)base[p]=pin_read(p);
 setup_text("TOGGLE ONLY SW2      ","S20 CANCEL           ");last=255;stable=0;
 for(;;){if(!pin_read(59))return;changed=0;found=255;
  for(p=0;p<80;p++)if(sw2_candidate(p)&&input_pin(p)&&pin_read(p)!=base[p]){changed++;found=p;}
  if(changed!=1){last=255;stable=0;}else if(found!=last){last=found;stable=0;}else if(stable<10)stable++;
  if(stable==10)break;
  Delay_ms(10);
 }
 {char msg[24];snprintf(msg,sizeof(msg),"SW2 P%c%u S19 SAVE   ",'A'+found/16,found%16);setup_text(msg,"S20 CANCEL           ");}
 while(pin_read(58)){if(!pin_read(59))return;Delay_ms(10);}
 if(save_config(map,found)){memcpy(keymap,map,16);sw2_pin=found;calibrated=1;setup_text("SETUP SAVED          ","STARTING             ");}
 else setup_text("FLASH SAVE FAILED    ","RESET TO RETRY       ");
 while(!pin_read(58))Delay_ms(10);
 Delay_ms(500);GLCD_clear();
}
