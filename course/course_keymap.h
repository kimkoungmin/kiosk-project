#ifndef TTG_COURSE_KEYMAP_H
#define TTG_COURSE_KEYMAP_H
/* Fill with the values actually returned by the course KeyGetKey().
 * 0 is a valid raw code. 255 is the course timeout value, NOT an input code.
 * No electrical scan order is inferred from the S-number on the PCB.
 */
#ifndef TTG_COURSE_KEY_CODES
#define TTG_COURSE_KEY_CODES {255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255}
#define TTG_COURSE_KEYMAP_READY 0
#else
#define TTG_COURSE_KEYMAP_READY 1
#endif
/* Array order: S3,S4,S5,S6,S9,S10,S11,S12,S13,S14,S15,S16,S17,S18,S19,S20. */
#endif
