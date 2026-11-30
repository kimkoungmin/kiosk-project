#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
typedef unsigned char INT8U;
typedef unsigned char BOOLEAN;
#define TRUE 1
#define FALSE 0
#define KEY_ALL_ROWS 255
static unsigned tick,raw,events;
static jmp_buf stop;
static void OSTimeDlyHMSM(unsigned h,unsigned m,unsigned s,unsigned ms){
 (void)h;(void)m;(void)s;assert(ms==10);tick++;
 /* bounce then long hold; release; second deliberate same key. */
 if(tick>600)longjmp(stop,1);
 if(tick==2||tick==4||(tick>=10&&tick<=550)||(tick>=570&&tick<=590))raw=0;
 else raw=255;
}
static void KeySelRow(unsigned row){assert(row==255);}
static BOOLEAN KeyIsKeyDown(void){return raw!=255;}
static INT8U KeyDecode(void){return (INT8U)raw;}
static void KeyBufIn(INT8U code){assert(code==0);events++;assert(tick==13||tick==573);}
#include "key_scan_task_press_only.inc"
int main(void){if(!setjmp(stop))KeyScanTask(0);assert(events==2);puts("PASS press-only scanner: bounce rejected, 30ms stability, 5s hold one event, second press accepted");return 0;}
