#include "ttg_ui.h"
#include "ttg_graphics.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void normal(TTG_App *a,unsigned menu,unsigned variant){ttg_app_key(a,19);if(menu>=3)ttg_app_key(a,18);ttg_app_key(a,3+menu%3);assert(a->view==VIEW_TYPE);ttg_app_key(a,15+variant);assert(a->view==VIEW_CONFIRM);ttg_app_key(a,6);}
int main(void){TTG_App a;TTG_Frame f;uint32_t id;unsigned i,j;uint8_t p[1024],q[1024];
 ttg_app_init(&a);ttg_skill(&a.model,100);
 assert(ttg_duration(&a.model,5)==180000);
 for(i=0;i<6;i++)for(j=0;j<2;j++){TTG_App b;ttg_app_init(&b);normal(&b,i,j);assert(b.model.order_count==1&&b.model.orders[0].menu==i&&b.model.orders[0].variant==j);}
 ttg_app_key(&a,20);assert(a.minutes==0);ttg_app_key(&a,6);assert(a.view==VIEW_TIME);
 ttg_app_key(&a,13);ttg_app_key(&a,9);ttg_app_key(&a,9);assert(a.minutes==17);
 for(i=0;i<40;i++){ttg_app_key(&a,9);}assert(a.minutes==30);
 for(i=0;i<40;i++){ttg_app_key(&a,10);}assert(!a.minutes);
 puts("PASS 12 variants, final physical buttons, zero/range limits");
 ttg_app_init(&a);ttg_skill(&a.model,100);normal(&a,0,0);assert(a.view==VIEW_RESULT);
 ttg_app_tick(&a,2990);assert(a.view==VIEW_RESULT);ttg_app_tick(&a,10);assert(a.view==VIEW_HOME);
 ttg_app_tick(&a,7000);assert(a.model.completed==1&&a.lcd_id==1);ttg_app_frame(&a,&f);assert(f.alarm&&!strcmp(f.lcd[0],"ORDER 001 READY"));
 normal(&a,1,0);ttg_app_tick(&a,2990);assert(a.lcd_id==1);ttg_app_tick(&a,10);assert(!a.lcd_id);assert(a.model.orders[1].remaining==102000);ttg_app_frame(&a,&f);assert(!strncmp(f.lcd[1],"##-",3));
 assert(a.model.orders[0].state==TTG_READY);puts("PASS 6x, 3s GLCD/LCD/alarm, next manufacture continues, 16-cell progress, READY history");
 assert(ttg_submit(&a.model,5,0,0,0,&id)==TTG_OK);ttg_skill(&a.model,130);assert(a.model.orders[1].total==120000&&a.model.orders[2].total==180000);assert(ttg_duration(&a.model,5)==234000);
 puts("PASS skill fixed on all existing orders; new order uses updated skill");
 ttg_app_init(&a);ttg_skill(&a.model,100);ttg_app_key(&a,20);ttg_app_key(&a,11);ttg_app_key(&a,6);ttg_app_key(&a,18);ttg_app_key(&a,3);ttg_app_key(&a,15);ttg_skill(&a.model,130);ttg_app_key(&a,6);assert(a.view==VIEW_MENU&&a.minutes==5&&a.page==1&&!a.model.order_count);
 ttg_app_key(&a,17);assert(a.page==0);ttg_app_key(&a,17);assert(a.page==0);
 puts("PASS final recheck returns to same page/time; page bounds");
 ttg_app_init(&a);ttg_skill(&a.model,100);assert(ttg_submit(&a.model,3,0,0,0,&id)==TTG_OK);ttg_app_key(&a,20);ttg_app_key(&a,11);ttg_app_key(&a,6);assert(a.view==VIEW_RESULT&&!strcmp(a.message,"NO AVAILABLE MENU"));ttg_app_tick(&a,3000);assert(a.view==VIEW_HOME&&a.model.orders[0].remaining==282000);
 puts("PASS all-menu unavailable, 3s home return, manufacturing continues");
 ttg_app_init(&a);ttg_skill(&a.model,100);for(i=0;i<10;i++){assert(ttg_submit(&a.model,0,0,0,0,&id)==TTG_OK);assert(id==i+1);ttg_app_tick(&a,13000);}assert(a.model.completed==10&&a.model.order_count==10&&!a.model.count);assert(ttg_submit(&a.model,0,0,0,0,&id)==TTG_FULL);ttg_app_frame(&a,&f);assert(!strcmp(f.lcd[0],"NO ORDER"));
 assert(ttg_app_command(&a,"DELAY 60")==TTG_INVALID&&ttg_app_command(&a,"CANCEL 1")==TTG_INVALID);
 puts("PASS cumulative 10-order cap after completion, NO ORDER, excluded commands rejected");
 ttg_app_init(&a);ttg_app_key(&a,19);ttg_app_frame(&a,&f);ttg_render(&f,p);ttg_app_key(&a,18);ttg_app_frame(&a,&f);ttg_render(&f,q);assert(memcmp(p,q,1024));ttg_app_key(&a,3);ttg_app_key(&a,15);ttg_app_frame(&a,&f);ttg_render(&f,q);assert(memcmp(p,q,1024));
 ttg_app_init(&a);a.real_ms=0xfffffff0u;normal(&a,0,0);ttg_app_tick(&a,3000);assert(a.view==VIEW_HOME);
 puts("PASS menu/category/confirmation graphics");return 0;
}
