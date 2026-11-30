#ifndef TTG_UI_H
#define TTG_UI_H
#include "ttg_core.h"
enum {VIEW_HOME,VIEW_TIME,VIEW_MENU,VIEW_TYPE,VIEW_CONFIRM,VIEW_RESULT};
typedef struct {
 TTG_Model model;
 unsigned view,page,menu,variant,minutes,timed;
 uint32_t real_ms,lcd_id,lcd_until,result_until;
 char message[22];
} TTG_App;
typedef struct {
 char glcd[8][22],lcd[2][17];
 unsigned alarm,risk,count,skill,view,page,menu,variant,timed,minutes;
 uint32_t estimate[6],completed;
} TTG_Frame;
void ttg_app_init(TTG_App *);
void ttg_app_tick(TTG_App *,uint32_t);
void ttg_app_key(TTG_App *,unsigned);
int ttg_app_command(TTG_App *,const char *);
void ttg_app_frame(const TTG_App *,TTG_Frame *);
#endif
