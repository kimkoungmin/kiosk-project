#include "ucos_ii.h"
#include "platform.h"
#include "ttg_ui.h"
#include "ttg_graphics.h"
#include <stdio.h>
#include <string.h>
#define TASK_COUNT 10
#define STACK_WORDS 768
#define FRAME_EVENT 1u
#define READY_EVENT 2u
#if OS_TICKS_PER_SEC != 1000
#error "This build requires 1ms BSP SysTick, as in the course PDF."
#endif
static TTG_App app;
static OS_EVENT *mutex,*keys_q,*work_sem,*clock_sem;
static OS_FLAG_GRP *events;
static void *key_storage[32];static unsigned tokens[21];
static OS_STK stacks[11][STACK_WORDS] __attribute__((aligned(8)));
static const char *const names[]={"Input","Order","Scheduler","Estimator","Kitchen","Clock","Display","Alert","UART","Monitor"};
static uint32_t last_tick,key_drops,context_per_second,stack_used[10],estimates[6];
static unsigned confirm_pending,skill_pending;
static void lock(void){INT8U e;OSMutexPend(mutex,0,&e);if(e!=OS_ERR_NONE)for(;;){}}
static void unlock(void){OSMutexPost(mutex);}
static void signal(unsigned flags){INT8U e;OSFlagPost(events,flags,OS_FLAG_SET,&e);}
static void Task_Input(void *p){(void)p;
#ifndef TTG_COURSE_BOARD
 unsigned prev=0,stable=0,held=0;
#endif
 for(;;){unsigned k=0;
#ifdef TTG_COURSE_BOARD
 k=board_key_event();
#else
 unsigned raw=board_key();if(raw!=prev){prev=raw;stable=0;}else if(stable<3)stable++;
 if(stable==3){if(!raw)held=0;else if(!held){held=1;k=raw;}}
#endif
 if(k&&k<=20&&OSQPost(keys_q,&tokens[k])!=OS_ERR_NONE){lock();key_drops++;unlock();}OSTimeDly(10);
 }}
static void Task_Order(void *p){INT8U e;unsigned *key;(void)p;for(;;){key=OSQPend(keys_q,0,&e);if(e!=OS_ERR_NONE)continue;lock();
 if(!confirm_pending){if(*key==6&&app.view==VIEW_CONFIRM){confirm_pending=1;OSSemPost(work_sem);}else ttg_app_key(&app,*key);}unlock();signal(FRAME_EVENT);}}
/* Only Scheduler mutates the model after startup. */
static void Task_Scheduler(void *p){INT8U e;(void)p;for(;;){uint32_t now,done;OSSemPend(work_sem,10,&e);lock();now=OSTimeGet();done=app.model.completed;ttg_app_tick(&app,now-last_tick);last_tick=now;
 if(skill_pending){ttg_skill(&app.model,skill_pending);skill_pending=0;}
 if(confirm_pending){ttg_app_key(&app,6);confirm_pending=0;}
 if(done!=app.model.completed)signal(READY_EVENT);
 unlock();signal(FRAME_EVENT);}}
static void Task_Estimator(void *p){unsigned i;(void)p;for(;;){lock();for(i=0;i<6;i++)estimates[i]=ttg_estimate(&app.model,i);unlock();OSTimeDly(100);}}
static void Task_Kitchen(void *p){INT8U e;(void)p;for(;;){OSSemPend(clock_sem,0,&e);if(e==OS_ERR_NONE)OSSemPost(work_sem);}}
static void Task_Clock(void *p){(void)p;for(;;){OSSemPost(clock_sem);OSTimeDly(10);}}
static void Task_Display(void *p){TTG_Frame f;INT8U e;unsigned i;(void)p;for(;;){OSFlagPend(events,FRAME_EVENT,OS_FLAG_WAIT_SET_ANY|OS_FLAG_CONSUME,100,&e);lock();ttg_app_frame(&app,&f);for(i=0;i<6;i++)f.estimate[i]=estimates[i];unlock();board_frame(&f);OSTimeDly(100);}}
static void Task_Alert(void *p){TTG_Frame f;INT8U e;(void)p;for(;;){OSFlagAccept(events,READY_EVENT,OS_FLAG_WAIT_SET_ANY|OS_FLAG_CONSUME,&e);lock();ttg_app_frame(&app,&f);unlock();board_alarm(f.alarm,0);OSTimeDly(10);}}
static void dispatch(const char *s){TTG_Frame f;TTG_Model model;char b[160];unsigned i,n=0;
 if(!strcmp(s,"HELP")){uart_write("KEY 1..20 | SCREEN | PIXELS | STATUS | STAT | QUEUE\r\nSKILL HIGH/MID/LOW (new orders only)\r\n");return;}
 if(!strncmp(s,"KEY ",4)){const char *q=s+4;unsigned valid=*q!=0;for(;*q;q++){if(*q<'0'||*q>'9'||n>20){valid=0;break;}n=n*10+(unsigned)(*q-'0');}if(valid&&n>=1&&n<=20)uart_write(OSQPost(keys_q,&tokens[n])==OS_ERR_NONE?"KEY QUEUED\r\n":"QUEUE FULL\r\n");else uart_write("INVALID KEY\r\n");return;}
 if(!strcmp(s,"SKILL HIGH"))n=80;else if(!strcmp(s,"SKILL MID"))n=100;else if(!strcmp(s,"SKILL LOW"))n=130;
 if(n){lock();if(skill_pending){unlock();uart_write("BUSY RETRY\r\n");return;}skill_pending=n;unlock();OSSemPost(work_sem);uart_write("SKILL QUEUED\r\n");return;}
 lock();ttg_app_frame(&app,&f);model=app.model;unlock();
 if(!strcmp(s,"SCREEN")){uart_write("BEGIN\r\n");for(i=0;i<8;i++){snprintf(b,sizeof(b),"G%u:%s\r\n",i,f.glcd[i]);uart_write(b);}for(i=0;i<2;i++){snprintf(b,sizeof(b),"L%u:%s\r\n",i,f.lcd[i]);uart_write(b);}snprintf(b,sizeof(b),"STATE:%u,0,%u,%u,%lu\r\nEND\r\n",f.alarm,f.count,f.skill,(unsigned long)f.completed);uart_write(b);return;}
 if(!strcmp(s,"PIXELS")){static uint8_t pixels[1024];const char *hex="0123456789ABCDEF";unsigned j;ttg_render(&f,pixels);uart_write("PIXELS_BEGIN\r\n");for(i=0;i<1024;i+=32){for(j=0;j<32;j++){b[j*2]=hex[pixels[i+j]>>4];b[j*2+1]=hex[pixels[i+j]&15];}b[64]=0;uart_write(b);uart_write("\r\n");}uart_write("PIXELS_END\r\n");return;}
 if(!strcmp(s,"QUEUE")){for(i=0;i<model.order_count;i++){TTG_Order *o=&model.orders[i];snprintf(b,sizeof(b),"%03lu %s %s/%s SKILL=%u TOTAL=%lums LEFT=%lums\r\n",(unsigned long)o->id,o->state==TTG_READY?"READY":o->state==TTG_MAKING?"MAKING":"WAITING",ttg_names[o->menu],ttg_variants[o->menu][o->variant],o->skill,(unsigned long)o->total,(unsigned long)o->remaining);uart_write(b);}uart_write("END_QUEUE\r\n");return;}
 if(!strcmp(s,"STATUS")||!strcmp(s,"STAT")){lock();snprintf(b,sizeof(b),"APP_TASKS=10 CPU=%u%% CTX/S=%lu ACCEPTED=%u ACTIVE=%u DONE=%lu KEY_DROP=%lu\r\n",OSCPUUsage,(unsigned long)context_per_second,model.order_count,model.count,(unsigned long)model.completed,(unsigned long)key_drops);unlock();uart_write(b);if(!strcmp(s,"STAT"))for(i=0;i<10;i++){lock();n=stack_used[i];unlock();snprintf(b,sizeof(b),"%s STACK=%u/%u words\r\n",names[i],n,STACK_WORDS);uart_write(b);}return;}
 uart_write("INVALID COMMAND\r\n");
}
static void Task_UART(void *p){char s[64];unsigned n=0,overflow=0;(void)p;uart_write("TIME TO GO FINAL / 10 TASKS / 6X\r\nHELP for commands\r\n");for(;;){int c=uart_get();if(c<0){OSTimeDly(1);continue;}if(c=='\r'||c=='\n'){if(n||overflow){s[n]=0;if(overflow)uart_write("LINE TOO LONG\r\n");else dispatch(s);n=overflow=0;}}else if(c==8||c==127){if(!overflow&&n)n--;}else if(c>=32&&c<127){if(n<63)s[n++]=(char)c;else overflow=1;}}}
static void Task_Monitor(void *p){uint32_t prev=OSCtxSwCtr;unsigned i;(void)p;for(;;){OS_STK_DATA sd;uint32_t now;OSTimeDly(1000);now=OSCtxSwCtr;lock();context_per_second=now-prev;unlock();prev=now;for(i=0;i<10;i++)if(OSTaskStkChk(10+i,&sd)==OS_ERR_NONE){lock();stack_used[i]=sd.OSUsed;unlock();}}}
static void start(void *p){unsigned i;INT8U e;void (*tasks[])(void*)={Task_Input,Task_Order,Task_Scheduler,Task_Estimator,Task_Kitchen,Task_Clock,Task_Display,Task_Alert,Task_UART,Task_Monitor};(void)p;board_os_start();OSStatInit();last_tick=OSTimeGet();for(i=0;i<10;i++){e=OSTaskCreateExt(tasks[i],0,&stacks[i+1][STACK_WORDS-1],10+i,i+1,stacks[i+1],STACK_WORDS,0,OS_TASK_OPT_STK_CHK|OS_TASK_OPT_STK_CLR);if(e!=OS_ERR_NONE)for(;;)OSTimeDly(1000);}for(;;)OSTimeDly(1000);}
int main(void){INT8U e;unsigned i;board_init();ttg_app_init(&app);ttg_skill(&app.model,board_skill());OSInit();mutex=OSMutexCreate(7,&e);keys_q=OSQCreate(key_storage,32);work_sem=OSSemCreate(0);clock_sem=OSSemCreate(0);events=OSFlagCreate(FRAME_EVENT,&e);if(!mutex||!keys_q||!work_sem||!clock_sem||!events)for(;;){}for(i=0;i<=20;i++)tokens[i]=i;e=OSTaskCreateExt(start,0,&stacks[0][STACK_WORDS-1],8,0,stacks[0],STACK_WORDS,0,OS_TASK_OPT_STK_CHK|OS_TASK_OPT_STK_CLR);if(e!=OS_ERR_NONE)for(;;){}OSStart();return 0;}
