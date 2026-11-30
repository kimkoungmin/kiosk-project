/* Native course adapter: retain the existing course KeyInit/KeyHit/KeyGetKey.
 * No boot-time calibration and no replacement key scanner in this module.
 */
#include "includes.h"
#include "platform.h"
#include "course_input.h"
#include "course_keymap.h"
#include "ttg_graphics.h"
#include <stdio.h>
#include <string.h>
#if !TTG_COURSE_KEYMAP_READY
#error "Supply TTG_COURSE_KEY_CODES from the actual course scan codes (see course_keymap.h)."
#endif
/* Keep the original course key.c. These functions are NOT redefined here. */
static TTG_CourseInput input;
static const uint8_t scan_codes[16]=TTG_COURSE_KEY_CODES;
volatile uint32_t uart_rx_drops;
void board_init(void){BSP_Init();DelayMS(300);GLCD_init();GLCD_clear();LCD_initialize();GPIO_ResetBits(GPIOD,GPIO_Pin_15);}
void board_os_start(void){
 SysTick_Configuration();CommInit();
 if(!ttg_course_input_init(&input,scan_codes)){
  GLCD_xy(0,0);printf("INVALID KEY CODE MAP");
  for(;;)OSTimeDly(1000);
 }
 KeyInit(); /* Original driver initializes and creates its own scanner task. */
}
unsigned board_tick_hz(void){return OS_TICKS_PER_SEC;}
unsigned board_key_event(void){
 /* KeyHit reports queued data, not the physical pressed/released state.
  * 1-tick timeout avoids blocking Input forever on an empty queue.
  * Do not suppress identical codes here: a second deliberate press is valid.
  */
 if(!KeyHit())return 0;
 return ttg_course_input_decode(&input,KeyGetKey(1));
}
unsigned board_skill(void){
 /* Do not mistake the scan-code shift inputs for the SW1/SW2 GPIOs. */
#ifdef TTG_COURSE_READ_SKILL
 return TTG_COURSE_READ_SKILL();
#else
 return 130;
#endif
}
void board_frame(const TTG_Frame *f){unsigned r;char s[17];
#ifdef TTG_COURSE_GLCD_UPLOAD
 {static uint8_t pixels[1024];ttg_render(f,pixels);TTG_COURSE_GLCD_UPLOAD(pixels);}
#else
 {static char old[8][22];static unsigned valid;
 for(r=0;r<8;r++)if(!valid||strcmp(old[r],f->glcd[r])){GLCD_xy(r,0);printf("%-21.21s",f->glcd[r]);strcpy(old[r],f->glcd[r]);}valid=1;}
#endif
 snprintf(s,sizeof(s),"%-16.16s",f->lcd[0]);LCD_string(0x80,(uint8_t*)s);
 snprintf(s,sizeof(s),"%-16.16s",f->lcd[1]);LCD_string(0xc0,(uint8_t*)s);
 /* Optional framebuffer hook uses the actual driver, never guessed wiring. */
}
void board_alarm(unsigned on,unsigned risk){static unsigned last;unsigned i;(void)risk;
 if(on)GPIO_SetBits(GPIOD,GPIO_Pin_15);else GPIO_ResetBits(GPIOD,GPIO_Pin_15);
 if(on!=last)for(i=0;i<4;i++)LED_TOGGLE(i);
 last=on;
}
int uart_get(void){INT8U err,c;c=CommGetChar(COMM1,1,&err);return err==COMM_NO_ERR?c:-1;}
void uart_write(const char *s){while(*s)if(CommPutChar(COMM1,(INT8U)*s++,100)!=COMM_NO_ERR)break;}
