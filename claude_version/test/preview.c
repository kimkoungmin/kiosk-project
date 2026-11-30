/* PC용 화면 미리보기: 주요 화면을 PBM 이미지로 저장한다. (보드 코드 아님) */
#include "ttg_core.h"
#include "ttg_ui.h"
#include "ttg_view.h"
#include <stdio.h>
#include <string.h>

static uint8_t fb[TTG_GLCD_PAGES][TTG_GLCD_W];

static void save(const char *dir, const char *name, const TTG_GlcdIn *in)
{
    char path[256];
    FILE *f;
    int x, y;
    ttg_view_glcd(in, fb);
    snprintf(path, sizeof(path), "%s/%s.pbm", dir, name);
    f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "P1\n128 64\n");
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 128; x++) fputc((fb[y >> 3][x] >> (y & 7)) & 1 ? '1' : '0', f);
        fputc('\n', f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    TTG_Store s;
    TTG_GlcdIn in;
    uint8_t no, m, v;
    char l1[17], l2[17];
    unsigned i;

    ttg_store_init(&s, TTG_SKILL_MID);
    ttg_register(&s, TTG_LATTE, 0, 0, 0, 0, &no);       /* 기존 주문 2분 */
    ttg_start_next(&s, 0);
    memset(&in, 0, sizeof(in));
    for (i = 0; i < TTG_MENU_COUNT; i++) in.receive_ms[i] = ttg_receive_ms(&s, (uint8_t)i, 0);

    ttg_ui_init(&in.ui);                              save(dir, "01_home", &in);
    in.ui.screen = UI_TIME; in.ui.minutes = 17;       save(dir, "02_time", &in);
    in.ui.screen = UI_MENU; in.ui.timed = 1; in.ui.minutes = 5; in.ui.page = 0; save(dir, "03_menu_coffee_timed5", &in);
    in.ui.page = 1;                                   save(dir, "04_menu_noncoffee_timed5", &in);
    in.ui.timed = 0; in.ui.page = 0;                  save(dir, "05_menu_coffee_normal", &in);
    in.ui.screen = UI_TYPE; in.ui.menu = TTG_VANILLA; save(dir, "06_type_vanilla", &in);
    in.ui.menu = TTG_TEA;                             save(dir, "07_type_tea", &in);
    for (m = 0; m < TTG_MENU_COUNT; m++)
        for (v = 0; v < 2; v++) {
            char name[32];
            in.ui.screen = UI_CONFIRM; in.ui.menu = m; in.ui.variant = v;
            sprintf(name, "1%u_confirm_%s_%u", (unsigned)m, ttg_menu_en(m), (unsigned)v);
            for (i = 0; name[i]; i++) if (name[i] == ' ') name[i] = '_';
            save(dir, name, &in);
        }
    in.ui.screen = UI_RESULT; in.ui.result = RES_ORDER; in.ui.result_no = 3; save(dir, "20_result_order", &in);
    in.ui.result = RES_NO_MENU;                       save(dir, "21_result_nomenu", &in);
    in.ui.result = RES_CLOSED;                        save(dir, "22_result_closed", &in);
    in.ui.screen = UI_HOME; in.closed = 1;            save(dir, "23_home_closed", &in);

    ttg_view_lcd(&s, 60000, 0, l1, l2);
    printf("LCD making : [%s]\n", l1);
    ttg_view_lcd(&s, 60000, 1, l1, l2);
    printf("LCD alert  : [%s] [%s]\n", l1, l2);
    return 0;
}
