#!/usr/bin/env python3
"""TIME TO GO GLCD 글꼴/문구 생성기.

- Galmuri9(OFL) 글꼴에서 ASCII 95자 + 화면에 쓰는 한글 글자만 뽑아 비트맵으로 만든다.
- 한글은 1바이트 코드 0x80~0xFF로 바꾸고, 문구는 C 8진 이스케이프 문자열로 만든다.
  -> C 소스에 한글 리터럴이 전혀 없으므로 IAR(CP949)·GCC(UTF-8) 어디서든 같은 결과.

사용법: python3 tools/gen_font.py   (claude_version 폴더에서 실행)
출력:   src/ttg_font.c, src/ttg_text.h
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FONT_FILE = os.path.join(ROOT, "font", "Galmuri9.ttf")
FONT_SIZE = 10
GLYPH_H = 12          # 저장 높이(픽셀)
BASE_Y = 0            # 렌더 기준 위치

# 화면에 나오는 한글 문구. 이름 -> 문자열.
# 표기 규칙: '라떼', 범위는 '1~30분'
TEXTS = {
    "TXT_NORMAL":       "일반 주문",
    "TXT_TIMED":        "시간제한 주문",
    "TXT_CLOSED":       "주문 접수 마감",
    "TXT_WAIT_TITLE":   "대기 가능시간",
    "TXT_MIN":          "분",
    "TXT_QUICK":        "S11~S14 5/10/15/20분",
    "TXT_ADJUST":       "S9 +1분  S10 -1분",
    "TXT_RANGE_ENTER":  "S6 확인 (1~30분)",
    "TXT_SELECT_TYPE":  "종류 선택",
    "TXT_ICE_ONLY":     "ICE 전용",
    "TXT_HOT_ONLY":     "HOT 전용",
    "TXT_EXPECT":       "예상",
    "TXT_EXPECT_RECV":  "예상 수령",
    "TXT_UNAVAIL":      "불가",
    "TXT_LIMIT":        "제한",
    "TXT_CONFIRM_KEY":  "S6 주문 확정",
    "TXT_ORDER_DONE":   "주문 완료",
    "TXT_ORDER_NO":     "주문번호",
    "TXT_NO_MENU_KO1":  "주문 가능한 메뉴가",
    "TXT_NO_MENU_KO2":  "없습니다",
    "TXT_BACK_HOME":    "3초 후 처음 화면",
    "TXT_PREV_NEXT":    "S17 / S18",
    "TXT_CLOSED_FULL":  "10건 접수 완료",
    # 메뉴 6종
    "TXT_M_AMERICANO":  "아메리카노",
    "TXT_M_LATTE":      "카페라떼",
    "TXT_M_VANILLA":    "바닐라라떼",
    "TXT_M_SMOOTHIE":   "스무디",
    "TXT_M_ADE":        "에이드",
    "TXT_M_TEA":        "티",
    # 세부 종류 (ICE/HOT은 영문)
    "TXT_V_STRAWBERRY": "딸기",
    "TXT_V_CHOCO":      "초코",
    "TXT_V_LEMON":      "레몬",
    "TXT_V_GRAPE":      "청포도",
    "TXT_V_CHAMOMILE":  "캐모마일",
    "TXT_V_PEPPERMINT": "페퍼민트",
}


def main():
    font = ImageFont.truetype(FONT_FILE, FONT_SIZE)
    ko = []
    for s in TEXTS.values():
        for ch in s:
            if ord(ch) >= 0x80 and ch not in ko:
                ko.append(ch)
    if len(ko) > 128:
        sys.exit("한글 글자가 128자를 넘습니다: %d" % len(ko))
    chars = [chr(c) for c in range(32, 127)] + ko

    glyphs = []
    for ch in chars:
        adv = int(round(font.getlength(ch)))
        if ch == " ":
            adv = 4
        w = max(adv, 1)
        img = Image.new("1", (16, GLYPH_H), 0)
        ImageDraw.Draw(img).text((0, BASE_Y), ch, font=font, fill=1)
        rows = []
        for y in range(GLYPH_H):
            bits = 0
            for x in range(16):
                if img.getpixel((x, y)):
                    bits |= 1 << x
            rows.append(bits)
        glyphs.append((ch, w, rows))

    def code_of(ch):
        o = ord(ch)
        if 32 <= o < 127:
            return o
        return 0x80 + ko.index(ch)

    with open(os.path.join(ROOT, "src", "ttg_font.c"), "w", encoding="utf-8") as f:
        f.write("/* 자동 생성 파일: tools/gen_font.py. 직접 고치지 마세요.\n")
        f.write(" * 글꼴: Galmuri9 (c) Lee Minseo, SIL Open Font License 1.1 (font/OFL.md)\n */\n")
        f.write('#include "ttg_font.h"\n\n')
        f.write("const TTG_Glyph ttg_glyphs[TTG_GLYPH_COUNT] = {\n")
        for ch, w, rows in glyphs:
            name = ch if 32 < ord(ch) < 127 and ch not in "\\*/" else ("U+%04X" % ord(ch))
            f.write("  {%2d, {%s}}, /* %s */\n" % (w, ",".join("0x%04X" % r for r in rows), name))
        f.write("};\n")

    with open(os.path.join(ROOT, "src", "ttg_text.h"), "w", encoding="utf-8") as f:
        f.write("/* 자동 생성 파일: tools/gen_font.py. 직접 고치지 마세요.\n")
        f.write(" * 한글은 0x80~0xFF 1바이트 코드로 바꿔 8진 이스케이프로 적었다. */\n")
        f.write("#ifndef TTG_TEXT_H\n#define TTG_TEXT_H\n\n")
        for k, s in TEXTS.items():
            out = ""
            for ch in s:
                c = code_of(ch)
                if c >= 0x80:
                    out += "\\%03o" % c
                elif ch in '"\\':
                    out += "\\" + ch
                else:
                    out += ch
            f.write('#define %-18s "%s"   /* %s */\n' % (k, out, s))
        f.write("\n#endif\n")

    with open(os.path.join(ROOT, "src", "ttg_font.h"), "w", encoding="utf-8") as f:
        f.write("/* 자동 생성 파일: tools/gen_font.py */\n")
        f.write("#ifndef TTG_FONT_H\n#define TTG_FONT_H\n#include <stdint.h>\n\n")
        f.write("#define TTG_GLYPH_H      %d\n" % GLYPH_H)
        f.write("#define TTG_ASCII_COUNT  95\n")
        f.write("#define TTG_KO_COUNT     %d\n" % len(ko))
        f.write("#define TTG_GLYPH_COUNT  (TTG_ASCII_COUNT + TTG_KO_COUNT)\n\n")
        f.write("typedef struct { uint8_t width; uint16_t rows[TTG_GLYPH_H]; } TTG_Glyph;\n")
        f.write("extern const TTG_Glyph ttg_glyphs[TTG_GLYPH_COUNT];\n\n#endif\n")
    print("ASCII 95 + 한글 %d자 생성" % len(ko))


if __name__ == "__main__":
    main()
