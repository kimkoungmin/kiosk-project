#!/usr/bin/env python3
"""preview가 만든 PBM 화면들을 GLCD 색으로 확대해 한 장의 PNG로 모은다."""
import glob
import os
import sys
from PIL import Image, ImageDraw

src = sys.argv[1]
out = sys.argv[2]
files = sorted(glob.glob(os.path.join(src, "*.pbm")))
S, PAD, COLS = 3, 18, 3
W, H = 128 * S, 64 * S
rows = (len(files) + COLS - 1) // COLS
sheet = Image.new("RGB", (COLS * (W + PAD) + PAD, rows * (H + PAD + 14) + PAD), (245, 245, 240))
d = ImageDraw.Draw(sheet)
for i, f in enumerate(files):
    im = Image.open(f).convert("1")
    big = Image.new("RGB", (W, H), (190, 208, 150))
    px = im.load()
    bd = ImageDraw.Draw(big)
    for y in range(64):
        for x in range(128):
            if px[x, y] == 0:  # PBM 1 = 검정
                bd.rectangle([x * S, y * S, x * S + S - 1, y * S + S - 1], fill=(30, 45, 30))
    cx = PAD + (i % COLS) * (W + PAD)
    cy = PAD + (i // COLS) * (H + PAD + 14)
    d.text((cx, cy), os.path.basename(f)[:-4], fill=(60, 60, 60))
    sheet.paste(big, (cx, cy + 14))
sheet.save(out)
print(out)
