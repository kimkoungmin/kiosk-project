#include "ttg_ui.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
static void line(char *s,unsigned n,const char *fmt,...){va_list v;va_start(v,fmt);vsnprintf(s,n,fmt,v);va_end(v);}
static unsigned available(const TTG_App *a){unsigned i,n=0;for(i=0;i<6;i++)if(ttg_estimate(&a->model,i)<=a->minutes*60000u)n++;return n;}
static void show_result(TTG_App *a,const char *s){line(a->message,22,"%s",s);a->view=VIEW_RESULT;a->result_until=a->real_ms+3000;}
void ttg_app_init(TTG_App *a){memset(a,0,sizeof(*a));ttg_init(&a->model,130);a->menu=a->variant=TTG_NONE;}
void ttg_app_tick(TTG_App *a,uint32_t ms){
 /* Small bounded steps preserve exact notification start across delayed callers. */
 while(ms){uint32_t step=ms>10?10:ms;ms-=step;a->real_ms+=step;ttg_advance(&a->model,step*6);
 if(a->lcd_id&&(int32_t)(a->real_ms-a->lcd_until)>=0)a->lcd_id=0;
 if(!a->lcd_id&&(a->lcd_id=ttg_pop_ready(&a->model))!=0)a->lcd_until=a->real_ms+3000;
 if(a->view==VIEW_RESULT&&(int32_t)(a->real_ms-a->result_until)>=0)a->view=VIEW_HOME;
 }
}
void ttg_app_key(TTG_App *a,unsigned k){unsigned m;uint32_t id;int r;
 switch(a->view){
 case VIEW_HOME:
  if(k==19||k==20){if(a->model.order_count==10){show_result(a,"ORDER LIMIT 010");return;}a->timed=k==20;a->minutes=0;a->page=0;a->menu=a->variant=TTG_NONE;a->view=a->timed?VIEW_TIME:VIEW_MENU;}break;
 case VIEW_TIME:
  if(k>=11&&k<=14)a->minutes=(k-10)*5;
  if(k==9&&a->minutes<30)a->minutes++;
  if(k==10&&a->minutes)a->minutes--;
  if(k==6&&a->minutes){if(available(a))a->view=VIEW_MENU;else show_result(a,"NO AVAILABLE MENU");}break;
 case VIEW_MENU:
  if(k==17)a->page=0;
  if(k==18)a->page=1;
  if(k>=3&&k<=5){m=a->page*3+k-3;if(!a->timed||ttg_estimate(&a->model,m)<=a->minutes*60000u){a->menu=m;a->variant=TTG_NONE;a->view=VIEW_TYPE;}}break;
 case VIEW_TYPE:
  if(k==15||k==16){a->variant=k-15;a->view=VIEW_CONFIRM;}break;
 case VIEW_CONFIRM:
  if(k!=6)break;
  r=ttg_submit(&a->model,a->menu,a->variant,a->timed,a->minutes,&id);
  if(r==TTG_OK){char s[22];line(s,22,"ORDER %03lu ACCEPTED",(unsigned long)id);show_result(a,s);}
  else if(r==TTG_TOO_LATE){if(available(a)){a->menu=a->variant=TTG_NONE;a->view=VIEW_MENU;}else show_result(a,"NO AVAILABLE MENU");}
  else show_result(a,r==TTG_FULL?"ORDER LIMIT 010":"INVALID ORDER");
  break;
 default:break;
 }
}
int ttg_app_command(TTG_App *a,const char *s){
 if(!strcmp(s,"SKILL HIGH"))return ttg_skill(&a->model,80);
 if(!strcmp(s,"SKILL MID"))return ttg_skill(&a->model,100);
 if(!strcmp(s,"SKILL LOW"))return ttg_skill(&a->model,130);
 if(!strncmp(s,"KEY ",4)){unsigned n=0;const char *p=s+4;if(!*p)return TTG_INVALID;for(;*p;p++){if(*p<'0'||*p>'9'||n>20)return TTG_INVALID;n=n*10+(unsigned)(*p-'0');}if(n<1||n>20)return TTG_INVALID;ttg_app_key(a,n);return TTG_OK;}
 return TTG_INVALID;
}
void ttg_app_frame(const TTG_App *a,TTG_Frame *f){unsigned i;uint32_t sec;memset(f,0,sizeof(*f));
 f->view=a->view;f->page=a->page;f->menu=a->menu;f->variant=a->variant;f->timed=a->timed;f->minutes=a->minutes;f->count=a->model.count;f->skill=a->model.skill;f->completed=a->model.completed;f->alarm=a->lcd_id!=0;
 for(i=0;i<6;i++)f->estimate[i]=ttg_estimate(&a->model,i);
 strcpy(f->glcd[0],"TIME TO GO");
 switch(a->view){
 case VIEW_HOME:strcpy(f->glcd[2],"S19 NORMAL ORDER");strcpy(f->glcd[4],"S20 TIMED ORDER");if(a->model.order_count==10)strcpy(f->glcd[6],"ORDER LIMIT 010");break;
 case VIEW_TIME:line(f->glcd[2],22,"MAX WAIT %u MIN",a->minutes);strcpy(f->glcd[4],"S11-14:5/10/15/20");strcpy(f->glcd[5],"S9 +1 / S10 -1");strcpy(f->glcd[7],"S6 ENTER (1-30)");break;
 case VIEW_MENU:
  strcpy(f->glcd[0],a->page?"NON-COFFEE":"COFFEE");for(i=0;i<3;i++){unsigned m=a->page*3+i;sec=(f->estimate[m]+999)/1000;line(f->glcd[1+i*2],22,"S%u %s",i+3,ttg_names[m]);line(f->glcd[2+i*2],22,"%lu:%02lu %s",(unsigned long)(sec/60),(unsigned long)(sec%60),a->timed&&f->estimate[m]>a->minutes*60000u?"BLOCKED":"OK");}strcpy(f->glcd[7],"S17 PREV / S18 NEXT");break;
 case VIEW_TYPE:line(f->glcd[1],22,"%s",ttg_names[a->menu]);line(f->glcd[3],22,"S15 %s",ttg_variants[a->menu][0]);line(f->glcd[5],22,"S16 %s",ttg_variants[a->menu][1]);break;
 case VIEW_CONFIRM:
  strcpy(f->glcd[0],ttg_names[a->menu]);strcpy(f->glcd[1],ttg_variants[a->menu][a->variant]);sec=(f->estimate[a->menu]+999)/1000;line(f->glcd[5],22,"ETA %lu:%02lu MIN",(unsigned long)(sec/60),(unsigned long)(sec%60));strcpy(f->glcd[7],"S6 ENTER TO ORDER");break;
 case VIEW_RESULT:strcpy(f->glcd[3],a->message);break;
 }
 if(a->lcd_id){line(f->lcd[0],17,"ORDER %03lu READY",(unsigned long)a->lcd_id);strcpy(f->lcd[1],"PICK UP");}
 else if(a->model.count){const TTG_Order *o=&a->model.orders[a->model.current_index];unsigned filled=(o->total-o->remaining)*16u/o->total;line(f->lcd[0],17,"%03lu %.12s",(unsigned long)o->id,ttg_names[o->menu]);for(i=0;i<16;i++)f->lcd[1][i]=i<filled?'#':'-';f->lcd[1][16]=0;}
 else strcpy(f->lcd[0],"NO ORDER");
}
