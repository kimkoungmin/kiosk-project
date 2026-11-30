#ifndef TTG_CORE_H
#define TTG_CORE_H
#include <stdint.h>
#define TTG_MAX_ORDERS 10
#define TTG_READY_CAP 10
#define TTG_NONE 255
#define TTG_MENU_COUNT 6
enum {TTG_WAITING,TTG_MAKING,TTG_READY};
enum {TTG_OK,TTG_FULL,TTG_TOO_LATE,TTG_INVALID};
typedef struct {uint32_t id,remaining,total,eta,deadline;unsigned menu,variant,timed,state,skill;} TTG_Order;
typedef struct {
 uint32_t now,next_id,completed,ready[10];
 unsigned skill,count,order_count,current_index,ready_head,ready_count;
 TTG_Order orders[10];
} TTG_Model;
extern const char *const ttg_names[6];
extern const char *const ttg_variants[6][2];
void ttg_init(TTG_Model *,unsigned);
uint32_t ttg_duration(const TTG_Model *,unsigned);
uint32_t ttg_variant_duration(const TTG_Model *,unsigned,unsigned);
uint32_t ttg_estimate(const TTG_Model *,unsigned);
uint32_t ttg_variant_estimate(const TTG_Model *,unsigned,unsigned);
int ttg_submit(TTG_Model *,unsigned,unsigned,int,unsigned,uint32_t *);
void ttg_advance(TTG_Model *,uint32_t);
int ttg_skill(TTG_Model *,unsigned);
uint32_t ttg_pop_ready(TTG_Model *);
#endif
