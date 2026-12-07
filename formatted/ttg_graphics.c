#include "ttg_graphics.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const uint8_t font[][5] = {{0x3e, 0x51, 0x49, 0x45, 0x3e},
                                  {0, 0x42, 0x7f, 0x40, 0},
                                  {0x42, 0x61, 0x51, 0x49, 0x46},
                                  {0x21, 0x41, 0x45, 0x4b, 0x31},
                                  {0x18, 0x14, 0x12, 0x7f, 0x10},
                                  {0x27, 0x45, 0x45, 0x45, 0x39},
                                  {0x3c, 0x4a, 0x49, 0x49, 0x30},
                                  {1, 0x71, 9, 5, 3},
                                  {0x36, 0x49, 0x49, 0x49, 0x36},
                                  {6, 0x49, 0x49, 0x29, 0x1e},
                                  {0x7e, 9, 9, 9, 0x7e},
                                  {0x7f, 0x49, 0x49, 0x49, 0x36},
                                  {0x3e, 0x41, 0x41, 0x41, 0x22},
                                  {0x7f, 0x41, 0x41, 0x22, 0x1c},
                                  {0x7f, 0x49, 0x49, 0x49, 0x41},
                                  {0x7f, 9, 9, 9, 1},
                                  {0x3e, 0x41, 0x49, 0x49, 0x7a},
                                  {0x7f, 8, 8, 8, 0x7f},
                                  {0, 0x41, 0x7f, 0x41, 0},
                                  {0x20, 0x40, 0x41, 0x3f, 1},
                                  {0x7f, 8, 0x14, 0x22, 0x41},
                                  {0x7f, 0x40, 0x40, 0x40, 0x40},
                                  {0x7f, 2, 0x0c, 2, 0x7f},
                                  {0x7f, 4, 8, 0x10, 0x7f},
                                  {0x3e, 0x41, 0x41, 0x41, 0x3e},
                                  {0x7f, 9, 9, 9, 6},
                                  {0x3e, 0x41, 0x51, 0x21, 0x5e},
                                  {0x7f, 9, 0x19, 0x29, 0x46},
                                  {0x46, 0x49, 0x49, 0x49, 0x31},
                                  {1, 1, 0x7f, 1, 1},
                                  {0x3f, 0x40, 0x40, 0x40, 0x3f},
                                  {0x1f, 0x20, 0x40, 0x20, 0x1f},
                                  {0x3f, 0x40, 0x38, 0x40, 0x3f},
                                  {0x63, 0x14, 8, 0x14, 0x63},
                                  {7, 8, 0x70, 8, 7},
                                  {0x61, 0x51, 0x49, 0x45, 0x43}};
static unsigned glyph(char c, unsigned j) {
    if (c >= 'a' && c <= 'z')
        c -= 32;
    if (c >= '0' && c <= '9')
        return font[c - '0'][j];
    if (c >= 'A' && c <= 'Z')
        return font[10 + c - 'A'][j];
    if (c == '-')
        return 8;
    if (c == ':')
        return j == 2 ? 0x24 : 0;
    if (c == '/')
        return 0x40u >> (j + 1);
    if (c == '*')
        return j == 2 ? 0x3e : (j == 1 || j == 3 ? 0x14 : 8);
    if (c == '#')
        return j == 1 || j == 3 ? 0x7f : 0x14;
    if (c == '+')
        return j == 2 ? 0x3e : 8;
    return 0;
}

static void pixel(uint8_t *b, unsigned x, unsigned y) {
    if (x < 128 && y < 64)
        b[(y / 8) * 128 + x] |= 1u << (y % 8);
}

#include "ttg_font_ko.h"

void ttg_text_ko(uint8_t *b, unsigned x, unsigned y, const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    unsigned c, j, k, n;
    while (*p) {
        if (*p < 128) {
            c = *p++;
            if (x + 6 > 128)
                break;
            for (j = 0; j < 5; j++) {
                unsigned g = glyph((char)c, j);
                for (k = 0; k < 7; k++)
                    if (g & (1u << k))
                        pixel(b, x + j, y + 2 + k);
            }
            x += 6;
        } else if (p[0] >= 0xE0 && p[0] <= 0xEF && p[1] && p[2] && (p[1] & 0xC0) == 0x80 &&
                   (p[2] & 0xC0) == 0x80) {
            c = ((p[0] & 15) << 12) | ((p[1] & 63) << 6) | (p[2] & 63);
            p += 3;
            if (x + 12 > 128)
                break;
            for (n = 0; n < TTG_KO_COUNT; n++)
                if (ttg_ko_font[n].code == c) {
                    for (k = 0; k < 12; k++)
                        for (j = 0; j < 12; j++)
                            if (ttg_ko_font[n].rows[k] & (1u << j))
                                pixel(b, x + j, y + k);
                    break;
                }
            x += 12;
        } else
            p++;
    }
}

static const char *const ko_names[] = {"\354\225\204\353\251\224\353\246\254\354\271\264\353\205\270",
                                       "\354\271\264\355\216\230\353\235\274\355\205\214",
                                       "\353\260\224\353\213\220\353\235\274\353\235\274\355\205\214",
                                       "\354\212\244\353\254\264\353\224\224",
                                       "\354\227\220\354\235\264\353\223\234",
                                       "\354\260\250"};
static const char *const ko_types[6][2] = {
    {"\354\225\204\354\235\264\354\212\244", "\355\225\253"},
    {"\354\225\204\354\235\264\354\212\244", "\355\225\253"},
    {"\354\225\204\354\235\264\354\212\244", "\355\225\253"},
    {"\353\224\270\352\270\260", "\354\264\210\354\275\234\353\246\277"},
    {"\353\240\210\353\252\254", "\354\262\255\355\217\254\353\217\204"},
    {"\354\272\220\353\252\250\353\247\210\354\235\274", "\355\216\230\355\215\274\353\257\274\355\212\270"}};
#include "ttg_screens.h"

static void erase_rect(uint8_t *b, unsigned x0, unsigned y0, unsigned x1, unsigned y1) {
    unsigned x, y;
    for (y = y0; y < y1 && y < 64; y++)
        for (x = x0; x < x1 && x < 128; x++)
            b[(y / 8) * 128 + x] &= (uint8_t) ~(1u << (y % 8));
}

static void large_number(uint8_t *b, unsigned x, unsigned y, unsigned v, unsigned width) {
    char s[12];
    unsigned i, j, k, n, at;
    if (width == 3)
        snprintf(s, sizeof(s), "%03u", v);
    else
        snprintf(s, sizeof(s), "%u", v);
    n = (unsigned)strlen(s);
    at = x;
    for (i = 0; i < n; i++) {
        unsigned c = (unsigned)(s[i] - '0');
        if (c > 9)
            continue;
        for (j = 0; j < 5; j++)
            for (k = 0; k < 7; k++)
                if (font[c][j] & (1u << k)) {
                    unsigned dx, dy;
                    for (dx = 0; dx < 3; dx++)
                        for (dy = 0; dy < 3; dy++)
                            pixel(b, at + 3 * j + dx, y + 3 * k + dy);
                }
        at += 18;
    }
}

static void copy_region(uint8_t *dest, const uint8_t *source, unsigned x0, unsigned y0, unsigned x1,
                        unsigned y1) {
    unsigned x, y;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) {
            unsigned idx = (y / 8) * 128 + x, mask = 1u << (y % 8);
            dest[idx] = (uint8_t)((dest[idx] & ~mask) | (source[idx] & mask));
        }
}

static const uint8_t *const confirmation_screens[6][2] = {
    {screen_conf_americano_ice, screen_conf_americano_hot},
    {screen_conf_latte_ice, screen_conf_latte_hot},
    {screen_conf_vanilla_ice, screen_conf_vanilla_hot},
    {screen_conf_smoothie_strawberry, screen_conf_smoothie_chocolate},
    {screen_conf_ade_lemon, screen_conf_ade_grape},
    {screen_conf_tea_chamomile, screen_conf_tea_peppermint}};
static const uint32_t reference_duration[6] = {180000u, 240000u, 270000u, 420000u, 240000u, 300000u};
static const unsigned title_syllables[6] = {5, 4, 5, 3, 3, 1};
static void update_menu_values(const TTG_Frame *f, uint8_t *out) {
    unsigned i, m, x, y, blocked, reference_blocked;
    char s[48];
    for (i = 0; i < 3; i++) {
        m = f->page * 3 + i;
        x = i == 0 ? 65 : i == 1 ? 1 : 65;
        y = i == 0 ? 17 : 49;
        blocked = f->timed && f->estimate[m] > f->minutes * 60000u;
        reference_blocked = f->page == 1 && i == 0;
        if (f->estimate[m] == reference_duration[m] && blocked == reference_blocked) {
            continue;
        }
        if (f->estimate[m] == reference_duration[m] && reference_blocked && !blocked) {
            erase_rect(out, 108, 12, 128, 31);
            continue;
        }
        erase_rect(out, x, y, i == 1 ? 63 : 128, y + 14);
        snprintf(s, sizeof(s), "S%u %lu:%02lu", i + 3, (unsigned long)(f->estimate[m] / 60000u),
                 (unsigned long)((f->estimate[m] / 1000u) % 60u));
        ttg_text_ko(out, x, y, s);
        if (blocked)
            ttg_text_ko(out, i == 1 ? 49 : 113, y, "X");
    }
}

void ttg_render(const TTG_Frame *f, uint8_t out[1024]) {
    const uint8_t *screen = screen_home;
    char line[48];
    unsigned sec;
    switch (f->view) {
        case VIEW_HOME:
            screen = strstr(f->glcd[6], "LIMIT") ? screen_home_closed : screen_home;
            break;
        case VIEW_TIME:
            screen = screen_time;
            break;
        case VIEW_MENU:
            screen = f->page ? screen_menu_other_timed
                             : (f->timed ? screen_menu_coffee_timed : screen_menu_coffee_normal);
            break;
        case VIEW_TYPE:
            screen = f->menu == 5 ? screen_type_tea : screen_type_vanilla;
            break;
        case VIEW_CONFIRM:
            if (f->menu < 6 && f->variant < 2)
                screen = confirmation_screens[f->menu][f->variant];
            break;
        case VIEW_RESULT:
            if (strstr(f->glcd[3], "ORDERS CLOSED") || strstr(f->glcd[3], "LIMIT"))
                screen = screen_result_closed;
            else if (strstr(f->glcd[3], "ACCEPTED"))
                screen = screen_result_order;
            else
                screen = screen_result_no_menu;
            break;
    }
    memcpy(out, screen, 1024);
    if (f->view == VIEW_TIME && f->minutes != 17) {
        erase_rect(out, 92, 0, 128, 24);
        large_number(out, f->minutes < 10 ? 106 : 88, 1, f->minutes, 0);
    }
    if (f->view == VIEW_MENU)
        update_menu_values(f, out);
    if (f->view == VIEW_TYPE && f->menu < 6 && f->menu != 2 && f->menu != 5) {
        erase_rect(out, 0, 0, 46, 52);
        copy_region(out, confirmation_screens[f->menu][0], 0, 0, 46, 52);
        erase_rect(out, 46, 0, 128, 62);
        ttg_text_ko(out, 46, 0, ko_names[f->menu]);
        ttg_text_ko(out, 46, 15, "\354\242\205\353\245\230 \354\204\240\355\203\235");
        snprintf(line, sizeof(line), "S15 %s", ko_types[f->menu][0]);
        ttg_text_ko(out, 46, 30, line);
        snprintf(line, sizeof(line), "S16 %s", ko_types[f->menu][1]);
        ttg_text_ko(out, 46, 46, line);
    }
    if (f->view == VIEW_CONFIRM && f->menu < 6 && f->variant < 2) {
        erase_rect(out, 44, 12, 128, 27);
        ttg_text_ko(out, 48 + title_syllables[f->menu] * 12, 0,
                    f->menu < 3 ? (f->variant ? "HOT" : "ICE") : ko_types[f->menu][f->variant]);
    }
    if (f->view == VIEW_CONFIRM && f->menu < 6 && f->variant < 2 &&
        f->estimate[f->menu] != reference_duration[f->menu]) {
        erase_rect(out, 44, 36, 105, 50);
        sec = (unsigned)((f->estimate[f->menu] + 999u) / 1000u);
        snprintf(line, sizeof(line), "%u:%02u", sec / 60, sec % 60);
        ttg_text_ko(out, 46, 35, line);
    }
    if (f->view == VIEW_RESULT && screen == screen_result_order) {
        unsigned id = (unsigned)strtoul(f->glcd[3] + 6, 0, 10);
        if (id != 3) {
            erase_rect(out, 62, 16, 128, 50);
            large_number(out, 66, 21, id % 1000u, 3);
        }
    }
}

void ttg_setup_ko(uint8_t out[1024], const char *a) {
    char line[80];
    unsigned n = 0;
    memset(out, 0, 1024);
    ttg_text_ko(out, 0, 0, "\353\263\264\353\223\234 \354\264\210\352\270\260 \354\204\244\354\240\225");
    if (!strncmp(a, "PRESS S", 7) && (n = (unsigned)strtoul(a + 7, 0, 10)) != 0) {
        snprintf(line, sizeof(line),
                 "S%u \353\210\204\353\245\264\352\263\240 \353\226\274\354\204\270\354\232\224", n);
        ttg_text_ko(out, 0, 20, line);
    } else if (strstr(a, "TOGGLE"))
        ttg_text_ko(out, 0, 20,
                    "SW2\353\247\214 \354\233\200\354\247\201\354\235\264\354\204\270\354\232\224");
    else if (strstr(a, "S19 SAVE")) {
        snprintf(line, sizeof(line), "SW2 %.4s", a + 4);
        ttg_text_ko(out, 0, 18, line);
        ttg_text_ko(out, 0, 32, "S19 \354\240\200\354\236\245");
    } else if (strstr(a, "SAVED"))
        ttg_text_ko(out, 0, 20, "\354\240\200\354\236\245 \354\231\204\353\243\214");
    else
        ttg_text_ko(out, 0, 20,
                    "\354\240\200\354\236\245 \354\213\244\355\214\250 \354\236\254\354\213\234\354\236\221");
    ttg_text_ko(out, 0, 50, "S20 \352\261\264\353\204\210\353\233\260\352\270\260");
}
