#include "course_input.h"
#include <string.h>
static const uint8_t physical[16]={3,4,5,6,9,10,11,12,13,14,15,16,17,18,19,20};
int ttg_course_input_init(TTG_CourseInput *s,const uint8_t codes[16]){
 unsigned i,j;memset(s,0,sizeof(*s));s->codes=codes;s->last_raw=255;
 for(i=0;i<16;i++){if(codes[i]==255)return 0;for(j=0;j<i;j++)if(codes[j]==codes[i])return 0;}
 s->valid=1;return 1;
}
unsigned ttg_course_input_decode(TTG_CourseInput *s,unsigned raw){
 unsigned i;if(raw>=255){s->timeouts++;return 0;}s->last_raw=raw;
 if(s->valid)for(i=0;i<16;i++)if(s->codes[i]==raw)return physical[i];
 s->unmapped++;return 0;
}
