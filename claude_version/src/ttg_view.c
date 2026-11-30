/*
 * ttg_view.c - GLCD 화면과 문자 LCD 문구 만들기
 * 최종 기획안 6절(2x2 메뉴, 픽셀 이미지), 9·10절(화면 흐름), 16·17절(문자 LCD) 구현.
 */
#include "ttg_view.h"
#include "ttg_font.h"
#include "ttg_text.h"
#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------------- 기본 그리기 */
static uint8_t (*g_fb)[TTG_GLCD_W];
static int g_ox, g_oy, g_s = 1;            /* 그림 원점과 배율 */

static void raw_px(int x, int y, int on)
{
    if (x < 0 || y < 0 || x >= (int)TTG_GLCD_W || y >= (int)TTG_GLCD_H) return;
    if (on) g_fb[y >> 3][x] |= (uint8_t)(1u << (y & 7));
    else    g_fb[y >> 3][x] &= (uint8_t)~(1u << (y & 7));
}

/* 그림용 점: 원점 + 배율 적용 */
static void px(int x, int y)
{
    int i, j;
    for (j = 0; j < g_s; j++)
        for (i = 0; i < g_s; i++)
            raw_px(g_ox + x * g_s + i, g_oy + y * g_s + j, 1);
}

static void hline(int x0, int x1, int y) { for (; x0 <= x1; x0++) px(x0, y); }
static void vline(int x, int y0, int y1) { for (; y0 <= y1; y0++) px(x, y0); }
static void rect(int x0, int y0, int x1, int y1) { hline(x0, x1, y0); hline(x0, x1, y1); vline(x0, y0, y1); vline(x1, y0, y1); }

static void line(int x0, int y0, int x1, int y1)          /* 브레젠험 직선 */
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;
    for (;;) {
        px(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* 체크 무늬 채우기 (짙은 음료) */
static void shade(int x0, int y0, int x1, int y1, int sparse)
{
    int x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++)
            if (sparse ? ((x % 2 == 0) && (y % 2 == 0)) : ((x + y) % 2 == 0)) px(x, y);
}

static void box_fill(int x0, int y0, int x1, int y1, int on)  /* 화면 좌표 */
{
    int x, y;
    for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) raw_px(x, y, on);
}

/* 회색 처리: 영역의 점을 체크 무늬로 지워 흐리게 보이게 한다(선택 불가 메뉴) */
static void gray_out(int x0, int y0, int x1, int y1)
{
    int x, y;
    for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) if ((x + y) & 1) raw_px(x, y, 0);
}

static void origin(int x, int y, int s) { g_ox = x; g_oy = y; g_s = s; }

/* ---------------------------------------------------------------- 글자 */
static const TTG_Glyph *glyph_of(uint8_t c)
{
    if (c >= 0x80u) {
        unsigned k = (unsigned)(c - 0x80u);
        return k < TTG_KO_COUNT ? &ttg_glyphs[TTG_ASCII_COUNT + k] : &ttg_glyphs['?' - 32];
    }
    if (c < 32u || c > 126u) c = '?';
    return &ttg_glyphs[c - 32u];
}

unsigned ttg_text_width(const char *s, unsigned scale)
{
    unsigned w = 0;
    while (*s) w += glyph_of((uint8_t)*s++)->width * scale;
    return w;
}

/* on=1 검은 글자, on=0 흰 글자(반전 띠 위) */
static unsigned text_c(int x, int y, const char *s, unsigned scale, int on)
{
    int x0 = x;
    while (*s) {
        const TTG_Glyph *g = glyph_of((uint8_t)*s++);
        unsigned r, c, i, j;
        for (r = 0; r < TTG_GLYPH_H; r++)
            for (c = 0; c < 16u; c++)
                if (g->rows[r] & (1u << c))
                    for (j = 0; j < scale; j++)
                        for (i = 0; i < scale; i++)
                            raw_px(x + (int)(c * scale + i), y + (int)(r * scale + j), on);
        x += (int)(g->width * scale);
    }
    return (unsigned)(x - x0);
}

static unsigned text(int x, int y, const char *s) { return text_c(x, y, s, 1, 1); }

static void text_center(int y, const char *s, unsigned scale)
{
    int w = (int)ttg_text_width(s, scale);
    text_c(((int)TTG_GLCD_W - w) / 2, y, s, scale, 1);
}

/* 반전 띠 + 가운데 글자 (버튼 안내) */
static void band(int y, const char *s)
{
    int w = (int)ttg_text_width(s, 1);
    box_fill(0, y, (int)TTG_GLCD_W - 1, y + 11, 1);
    text_c(((int)TTG_GLCD_W - w) / 2, y, s, 1, 0);
}

/* 기계시간 ms -> "m:ss" (초 단위 올림: 0.2초 남아도 0:00으로 보이지 않게) */
static void fmt_mmss(char *buf, uint32_t ms)
{
    uint32_t sec = (ms + 999u) / 1000u;
    sprintf(buf, "%lu:%02lu", (unsigned long)(sec / 60u), (unsigned long)(sec % 60u));
}

/* ---------------------------------------------------------------- 메뉴 이름 */
static const char *const k_menu_ko[TTG_MENU_COUNT] = {
    TXT_M_AMERICANO, TXT_M_LATTE, TXT_M_VANILLA, TXT_M_SMOOTHIE, TXT_M_ADE, TXT_M_TEA
};
static const char *const k_variant_ko[TTG_MENU_COUNT][2] = {
    { "ICE", "HOT" }, { "ICE", "HOT" }, { "ICE", "HOT" },
    { TXT_V_STRAWBERRY, TXT_V_CHOCO }, { TXT_V_LEMON, TXT_V_GRAPE }, { TXT_V_CHAMOMILE, TXT_V_PEPPERMINT }
};
static const char *const k_menu_en[TTG_MENU_COUNT] = {
    "AMERICANO", "CAFE LATTE", "VANILLA LT", "SMOOTHIE", "ADE", "TEA"
};
static const char *const k_variant_en[TTG_MENU_COUNT][2] = {
    { "ICE", "HOT" }, { "ICE", "HOT" }, { "ICE", "HOT" },
    { "STRAWBERRY", "CHOCO" }, { "LEMON", "GREEN GRAPE" }, { "CHAMOMILE", "PEPPERMINT" }
};

const char *ttg_menu_en(uint8_t m) { return m < TTG_MENU_COUNT ? k_menu_en[m] : "?"; }
const char *ttg_variant_en(uint8_t m, uint8_t v) { return (m < TTG_MENU_COUNT && v < 2u) ? k_variant_en[m][v] : "?"; }

/* ---------------------------------------------------------------- 픽셀 그림 (논리 20x22) */
static void pic_ice_glass(void)           /* 위가 넓은 유리잔 + 빨대 */
{
    line(1, 5, 3, 21); line(16, 5, 14, 21); hline(1, 16, 5); hline(3, 14, 21);
    line(10, 19, 15, 0); line(11, 19, 16, 0);
}
static void pic_ice_cubes(void) { rect(4, 8, 7, 11); rect(9, 10, 12, 13); }

static void pic_hot_mug(void)             /* 머그 + 손잡이 + 김 */
{
    rect(1, 8, 13, 21); rect(14, 11, 17, 17);
    px(4, 1); px(5, 2); px(4, 3); px(5, 4); px(4, 5);
    px(8, 1); px(9, 2); px(8, 3); px(9, 4); px(8, 5);
}

static void pic_smoothie(uint8_t v)       /* 뚜껑 컵 + 굵은 빨대 */
{
    line(2, 9, 4, 21); line(15, 9, 13, 21); hline(4, 13, 21);
    hline(1, 16, 9); hline(3, 14, 7); px(2, 8); px(15, 8);
    vline(8, 0, 6); vline(9, 0, 6);
    if (v == 0u) {                         /* 딸기: 씨앗 점이 박힌 딸기 */
        hline(6, 11, 12); hline(5, 12, 13); hline(6, 11, 15); hline(7, 10, 17); px(8, 18); px(9, 18);
        px(5, 14); px(12, 14); px(6, 16); px(11, 16); px(8, 11); px(9, 11);
    } else {                               /* 초코: 진한 가로줄 */
        int y; for (y = 12; y <= 19; y += 2) hline(4, 13, y);
    }
}

static void pic_ade(uint8_t v)            /* 긴 유리잔 + 기포 + 과일 */
{
    rect(4, 6, 15, 21);
    px(7, 18); px(11, 15); px(8, 12); px(12, 19); px(10, 9);
    if (v == 0u) {                         /* 레몬 조각 */
        rect(0, 1, 6, 7); line(0, 1, 6, 7); line(6, 1, 0, 7); vline(3, 1, 7); hline(0, 6, 4);
    } else {                               /* 청포도 송이 */
        rect(0, 1, 2, 3); rect(3, 1, 5, 3); rect(1, 4, 3, 6); rect(4, 4, 6, 6); rect(2, 7, 4, 9); vline(3, 0, 1);
    }
}

static void pic_tea(uint8_t v)            /* 찻잔 + 받침 + 티백 */
{
    hline(1, 15, 11); line(1, 11, 4, 18); line(15, 11, 12, 18); hline(4, 12, 18);
    rect(16, 12, 18, 15); hline(0, 18, 20);
    line(8, 11, 12, 4); rect(11, 0, 16, 4);
    if (v == 0u) {                         /* 캐모마일 꽃 */
        px(3, 2); px(2, 1); px(4, 1); px(2, 3); px(4, 3); px(3, 0); px(3, 4); px(1, 2); px(5, 2);
    } else {                               /* 페퍼민트 잎 */
        line(0, 6, 5, 1); line(0, 6, 2, 2); line(2, 2, 5, 1); line(0, 6, 4, 5); line(4, 5, 5, 1);
    }
}

/* 커피 내용물: 아메리카노 진하게, 라떼는 아래만 진하게 + 우유 거품, 바닐라는 + 점 */
static void coffee_fill(uint8_t menu, uint8_t hot)
{
    int x0 = hot ? 2 : 4, x1 = hot ? 12 : 13, top = hot ? 10 : 13, bot = 20;
    if (menu == TTG_AMERICANO) { shade(x0, top, x1, bot, 0); return; }
    shade(x0, top + 4, x1, bot, 0);
    hline(x0, x1, top + 3);
    if (menu == TTG_VANILLA) { px(x0 + 2, top + 1); px(x0 + 5, top); px(x0 + 8, top + 1); }
}

/* 메뉴 + 세부 종류 그림. variant 255 = 종류 선택 전 기본 그림 */
static void draw_drink(int x, int y, int scale, uint8_t menu, uint8_t variant)
{
    origin(x, y, scale);
    if (menu <= TTG_VANILLA) {
        if (variant == 1u) { pic_hot_mug(); coffee_fill(menu, 1); }
        else { pic_ice_glass(); coffee_fill(menu, 0); if (variant == 0u) pic_ice_cubes(); }
    } else if (menu == TTG_SMOOTHIE) pic_smoothie(variant == 1u ? 1u : 0u);
    else if (menu == TTG_ADE)        pic_ade(variant == 1u ? 1u : 0u);
    else                             pic_tea(variant == 1u ? 1u : 0u);
    origin(0, 0, 1);
}

/* ---------------------------------------------------------------- 화면별 */
static void scr_home(const TTG_GlcdIn *in)
{
    draw_drink(2, 1, 1, TTG_AMERICANO, 1);
    text_c(30, 2, "TIME TO GO", 1, 1);
    origin(0, 0, 1); hline(30, 124, 15);
    text(6, 24, "S19"); text(30, 24, TXT_NORMAL);
    text(6, 38, "S20"); text(30, 38, TXT_TIMED);
    if (in->closed) band(52, TXT_CLOSED);
}

static void scr_time(const TTG_GlcdIn *in)
{
    char num[8];
    unsigned w;
    text(0, 1, TXT_WAIT_TITLE);
    sprintf(num, "%u", (unsigned)in->ui.minutes);
    w = ttg_text_width(num, 2) + ttg_text_width(TXT_MIN, 1);
    text_c(126 - (int)w, -1, num, 2, 1);
    text(126 - (int)ttg_text_width(TXT_MIN, 1), 10, TXT_MIN);
    text(0, 24, TXT_QUICK);
    text(0, 37, TXT_ADJUST);
    band(52, TXT_RANGE_ENTER);
}

static void menu_cell(const TTG_GlcdIn *in, int cx, int cy, uint8_t slot)
{
    uint8_t m = (uint8_t)(in->ui.page * 3u + slot);
    char buf[24], t[12];
    int ok = ttg_ui_menu_selectable(&in->ui, m, in->receive_ms);
    text(cx + 2, cy + 2, k_menu_ko[m]);
    fmt_mmss(t, in->receive_ms[m]);
    sprintf(buf, "S%u %s", (unsigned)(slot + 3u), t);
    text(cx + 2, cy + 17, buf);
    if (!ok) {                                   /* 선택 불가: 취소선 + '불가' + 시간 흐리게 */
        unsigned w = ttg_text_width(k_menu_ko[m], 1);
        text(cx + 3 + (int)ttg_text_width(buf, 1) + 3, cy + 17, TXT_UNAVAIL);
        origin(0, 0, 1);
        hline(cx + 1, cx + 3 + (int)w, cy + 7);
        gray_out(cx + 2, cy + 17, cx + 2 + (int)ttg_text_width(buf, 1), cy + 29);
    }
}

static void scr_menu(const TTG_GlcdIn *in)
{
    char pg[6];
    origin(0, 0, 1);
    vline(63, 0, 63); hline(0, 127, 31);
    /* 왼쪽 위: 카테고리명 + 픽셀 이미지 */
    text(2, 1, in->ui.page ? "NON-COFFEE" : "COFFEE");
    if (in->ui.page == 0u) draw_drink(4, 13, 1, TTG_LATTE, 1);
    else                   draw_drink(4, 13, 1, TTG_ADE, 0);
    sprintf(pg, "%u/2", (unsigned)(in->ui.page + 1u));
    text(40, 17, pg);
    menu_cell(in, 64, 0, 0);   /* S3 : 오른쪽 위   */
    menu_cell(in, 0, 32, 1);   /* S4 : 왼쪽 아래   */
    menu_cell(in, 64, 32, 2);  /* S5 : 오른쪽 아래 */
}

static void scr_type(const TTG_GlcdIn *in)
{
    char buf[24];
    uint8_t m = in->ui.menu;
    draw_drink(2, 4, 2, m, 255u);
    text(46, 0, k_menu_ko[m]);
    text(46, 13, m == TTG_TEA ? TXT_HOT_ONLY : (m >= TTG_SMOOTHIE ? TXT_ICE_ONLY : TXT_SELECT_TYPE));
    sprintf(buf, "S15 %s", k_variant_ko[m][0]); text(46, 30, buf);
    sprintf(buf, "S16 %s", k_variant_ko[m][1]); text(46, 44, buf);
}

static void scr_confirm(const TTG_GlcdIn *in)
{
    char t[12];
    uint8_t m = in->ui.menu;
    draw_drink(2, 2, 2, m, in->ui.variant);
    text(46, 0, k_menu_ko[m]);
    text(46, 12, k_variant_ko[m][in->ui.variant]);
    text(46, 25, TXT_EXPECT_RECV);
    fmt_mmss(t, in->receive_ms[m]);
    text(46, 38, t);
    band(52, TXT_CONFIRM_KEY);
}

static void scr_result(const TTG_GlcdIn *in)
{
    char num[6];
    switch (in->ui.result) {
    case RES_ORDER:
        text_center(0, TXT_ORDER_DONE, 1);
        text(14, 25, TXT_ORDER_NO);
        sprintf(num, "%03u", (unsigned)in->ui.result_no);
        text_c(64, 15, num, 3, 1);
        break;
    case RES_NO_MENU:
        text_center(2, "NO AVAILABLE MENU", 1);
        text_center(20, TXT_NO_MENU_KO1, 1);
        text_center(32, TXT_NO_MENU_KO2, 1);
        break;
    default:
        text_center(14, TXT_CLOSED_FULL, 1);
        text_center(28, TXT_CLOSED, 1);
        break;
    }
    text_center(52, TXT_BACK_HOME, 1);
}

void ttg_view_glcd(const TTG_GlcdIn *in, uint8_t fb[TTG_GLCD_PAGES][TTG_GLCD_W])
{
    g_fb = fb;
    memset(fb, 0, TTG_GLCD_PAGES * TTG_GLCD_W);
    origin(0, 0, 1);
    switch (in->ui.screen) {
    case UI_TIME:    scr_time(in);    break;
    case UI_MENU:    scr_menu(in);    break;
    case UI_TYPE:    scr_type(in);    break;
    case UI_CONFIRM: scr_confirm(in); break;
    case UI_RESULT:  scr_result(in);  break;
    default:         scr_home(in);    break;
    }
}

/* ---------------------------------------------------------------- 문자 LCD */
const uint8_t ttg_lcd_cgram[2][8] = {
    { 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x00 },   /* 1: 채운 칸 */
    { 0x1F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1F, 0x00 },   /* 2: 빈 칸   */
};

static void pad16(char *dst, const char *src)
{
    unsigned i = 0;
    while (i < 16u && src[i]) { dst[i] = src[i]; i++; }
    while (i < 16u) dst[i++] = ' ';
    dst[16] = '\0';
}

void ttg_view_lcd(const TTG_Store *s, uint32_t now_v, uint8_t alert_no,
                  char line1[17], char line2[17])
{
    char buf[24];
    const TTG_Order *o = ttg_making_order(s);

    if (alert_no) {                                   /* 17절 완료 알림 3초 */
        sprintf(buf, "ORDER %03u READY", (unsigned)alert_no);
        pad16(line1, buf);
        pad16(line2, "PICK UP");
    } else if (o) {                                   /* 16절 제조 진행 막대 */
        unsigned i, n = ttg_bar_cells(o, now_v);
        sprintf(buf, "%03u %s", (unsigned)o->no, ttg_menu_en(o->menu));
        pad16(line1, buf);
        for (i = 0; i < TTG_BAR_CELLS; i++) line2[i] = (char)(i < n ? TTG_LCD_CELL_FULL : TTG_LCD_CELL_EMPTY);
        line2[16] = '\0';
    } else {                                          /* 유휴 */
        pad16(line1, "NO ORDER");
        pad16(line2, "");
    }
}
