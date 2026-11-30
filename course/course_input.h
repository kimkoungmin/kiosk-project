#ifndef TTG_COURSE_INPUT_H
#define TTG_COURSE_INPUT_H
#include <stdint.h>
#define TTG_INPUT_COUNT 16u
typedef struct {
 const uint8_t *codes;
 unsigned valid,last_raw,unmapped,timeouts;
} TTG_CourseInput;
int ttg_course_input_init(TTG_CourseInput *,const uint8_t codes[16]);
unsigned ttg_course_input_decode(TTG_CourseInput *,unsigned raw);
#endif
