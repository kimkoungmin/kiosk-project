#include "course_input.h"
#include "ttg_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
/* Deliberately artificial raw values, NOT a board wiring claim. */
static const uint8_t codes[16]={0,23,99,7,31,32,50,51,52,53,71,72,80,81,90,91};
static void key(TTG_CourseInput *in,TTG_App *a,unsigned raw){ttg_app_key(a,ttg_course_input_decode(in,raw));}
int main(void){TTG_CourseInput in;TTG_App a;uint8_t bad[16];
 assert(ttg_course_input_init(&in,codes));
 assert(ttg_course_input_decode(&in,0)==3); /* raw zero must not be lost */
 assert(!ttg_course_input_decode(&in,255));assert(!ttg_course_input_decode(&in,101));
 ttg_app_init(&a);key(&in,&a,91);key(&in,&a,52);key(&in,&a,31);key(&in,&a,31);assert(a.minutes==17);
 key(&in,&a,7);key(&in,&a,0);key(&in,&a,71);key(&in,&a,7);assert(a.model.order_count==1);assert(a.model.orders[0].menu==0);
 ttg_app_tick(&a,15000);assert(a.model.completed==1);
 memcpy(bad,codes,16);bad[0]=255;assert(!ttg_course_input_init(&in,bad));
 memcpy(bad,codes,16);bad[0]=bad[1];assert(!ttg_course_input_init(&in,bad));
 assert(!ttg_course_input_decode(&in,23));
 puts("PASS raw zero, timeout, unmapped code, duplicate map rejection, two deliberate +1 presses, timed order and completion");return 0;
}
