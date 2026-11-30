#ifndef TTG_GRAPHICS_H
#define TTG_GRAPHICS_H
#include "ttg_ui.h"
void ttg_render(const TTG_Frame *,uint8_t out[1024]);
void ttg_text_ko(uint8_t *,unsigned,unsigned,const char *);
void ttg_setup_ko(uint8_t out[1024],const char *);
#endif
