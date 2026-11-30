"""Rebuild subset of Noto Sans CJK KR (SIL OFL); Pillow needed only here."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
root=Path(__file__).resolve().parents[1]
font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc',12,index=1)
chars=sorted(set(c for c in (root/'src/ttg_graphics.c').read_text() if '\uac00'<=c<='\ud7a3'))
rows=[]
for c in chars:
 im=Image.new('L',(12,12));ImageDraw.Draw(im).text((0,-3),c,font=font,fill=255,stroke_width=0)
 bits=[sum(1<<x for x in range(12) if im.getpixel((x,y))>=100) for y in range(12)]
 rows.append('{0x%04x,{%s}}'%(ord(c),','.join('0x%03x'%v for v in bits)))
(root/'src/ttg_font_ko.h').write_text('/* Generated 12px Noto Sans CJK subset; see vendor/font/OFL.txt. */\n#define TTG_KO_COUNT %du\nstatic const struct {uint16_t code,rows[12];} ttg_ko_font[]={\n%s\n};\n'%(len(chars),',\n'.join(rows)))
print(len(chars),'Korean glyphs')
