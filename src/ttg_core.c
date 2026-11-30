#include "ttg_core.h"
#include <string.h>
const char *const ttg_names[6]={"AMERICANO","CAFE LATTE","VAN LATTE","SMOOTHIE","ADE","TEA"};
const char *const ttg_variants[6][2]={{"ICE","HOT"},{"ICE","HOT"},{"ICE","HOT"},{"STRAWBERRY","CHOCOLATE"},{"LEMON","GREEN GRAPE"},{"CHAMOMILE","PEPPERMINT"}};
static const uint32_t machine[]={30000,30000,30000,60000,0,0};
static const uint32_t hand[]={30000,90000,120000,240000,120000,180000};
void ttg_init(TTG_Model *m,unsigned skill){memset(m,0,sizeof(*m));m->next_id=1;m->skill=skill;}
uint32_t ttg_duration(const TTG_Model *m,unsigned menu){return menu<6?machine[menu]+hand[menu]*m->skill/100:0;}
uint32_t ttg_variant_duration(const TTG_Model *m,unsigned menu,unsigned variant){return variant<2?ttg_duration(m,menu):0;}
uint32_t ttg_estimate(const TTG_Model *m,unsigned menu){unsigned i;uint32_t t=ttg_duration(m,menu);for(i=m->current_index;i<m->order_count;i++)t+=m->orders[i].remaining;return t;}
uint32_t ttg_variant_estimate(const TTG_Model *m,unsigned menu,unsigned variant){return variant<2?ttg_estimate(m,menu):0;}
static void estimates(TTG_Model *m){unsigned i;uint32_t t=0;for(i=m->current_index;i<m->order_count;i++){t+=m->orders[i].remaining;m->orders[i].eta=t;}}
int ttg_submit(TTG_Model *m,unsigned menu,unsigned variant,int timed,unsigned minutes,uint32_t *id){TTG_Order *o;
 if(menu>=6||variant>=2||(timed&&(minutes<1||minutes>30)))return TTG_INVALID;
 if(m->order_count>=10)return TTG_FULL;
 if(timed&&ttg_estimate(m,menu)>minutes*60000u)return TTG_TOO_LATE;
 o=&m->orders[m->order_count++];memset(o,0,sizeof(*o));o->id=m->next_id++;o->menu=menu;o->variant=variant;o->timed=timed!=0;o->skill=m->skill;
 o->total=o->remaining=ttg_duration(m,menu);o->deadline=m->now+minutes*60000u;o->state=m->count?TTG_WAITING:TTG_MAKING;m->count++;*id=o->id;estimates(m);return TTG_OK;
}
void ttg_advance(TTG_Model *m,uint32_t ms){m->now+=ms;
 while(m->count){TTG_Order *o=&m->orders[m->current_index];if(ms<o->remaining){o->remaining-=ms;break;}
 ms-=o->remaining;o->remaining=o->eta=0;o->state=TTG_READY;
 m->ready[(m->ready_head+m->ready_count)%10]=o->id;m->ready_count++;
 m->completed++;m->current_index++;m->count--;if(m->count)m->orders[m->current_index].state=TTG_MAKING;
 }estimates(m);
}
int ttg_skill(TTG_Model *m,unsigned k){if(k!=80&&k!=100&&k!=130)return TTG_INVALID;m->skill=k;return TTG_OK;}
uint32_t ttg_pop_ready(TTG_Model *m){uint32_t id;if(!m->ready_count)return 0;id=m->ready[m->ready_head];m->ready_head=(m->ready_head+1)%10;m->ready_count--;return id;}
