/* 자동 생성 파일: tools/gen_font.py */
#ifndef TTG_FONT_H
#define TTG_FONT_H
#include <stdint.h>

#define TTG_GLYPH_H      12
#define TTG_ASCII_COUNT  95
#define TTG_KO_COUNT     75
#define TTG_GLYPH_COUNT  (TTG_ASCII_COUNT + TTG_KO_COUNT)

typedef struct { uint8_t width; uint16_t rows[TTG_GLYPH_H]; } TTG_Glyph;
extern const TTG_Glyph ttg_glyphs[TTG_GLYPH_COUNT];

#endif
