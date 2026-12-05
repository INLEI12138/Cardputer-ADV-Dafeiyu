#!/usr/bin/env python3
"""扫描 src/*.cpp 里用到的字符，用思源黑体生成 12/16px 的 4bpp 抗锯齿子集字库 -> src/fonts.cpp/.h"""
import glob, os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(__file__), '..')
TTC = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'


def sc_index():
    for i in range(10):
        try:
            f = ImageFont.truetype(TTC, 12, index=i)
        except OSError:
            break
        if f.getname()[0].endswith(' SC'):
            return i
    return 0


chars = set(chr(c) for c in range(32, 127))
for p in glob.glob(os.path.join(ROOT, 'src', '*.cpp')):
    if p.endswith('fonts.cpp'):
        continue
    for ch in open(p, encoding='utf-8').read():
        if ord(ch) > 127:
            chars.add(ch)
chars = sorted(chars, key=ord)
idx = sc_index()


def build(name, size):
    font = ImageFont.truetype(TTC, size, index=idx)
    ascent = round(size * 0.88)
    glyphs, bmp = [], bytearray()
    for ch in chars:
        cv = size * 3
        im = Image.new('L', (cv, cv), 0)
        d = ImageDraw.Draw(im)
        ox, oy = size, size + ascent
        d.text((ox, oy), ch, font=font, fill=255, anchor='ls')
        adv = round(font.getlength(ch))
        if ch == ' ':
            adv = size // 3
        bb = im.getbbox()
        if not bb:
            glyphs.append((ord(ch), adv, 0, 0, 0, 0, len(bmp)))
            continue
        crop = im.crop(bb)
        w, h = crop.size
        # 稍微提高对比度，小屏上更清楚
        vals = [min(15, round(((v / 255) ** 0.8) * 15)) for v in crop.get_flattened_data()]
        if len(vals) % 2:
            vals.append(0)
        off = len(bmp)
        for i in range(0, len(vals), 2):
            bmp.append((vals[i] << 4) | vals[i + 1])
        glyphs.append((ord(ch), adv, bb[0] - ox, bb[1] - oy, w, h, off))
    src = [f'static const Glyph {name}_G[{len(glyphs)}] = {{']
    for g in glyphs:
        src.append('  {%d,%d,%d,%d,%d,%d,%d},' % g)
    src.append('};')
    src.append(f'static const uint8_t {name}_B[{len(bmp)}] = {{')
    for i in range(0, len(bmp), 32):
        src.append('  ' + ','.join(str(b) for b in bmp[i:i + 32]) + ',')
    src.append('};')
    src.append(f'const Font {name} = {{{name}_G, {len(glyphs)}, {name}_B, {size}, {ascent}}};')
    return '\n'.join(src), len(bmp)


out = ['// 自动生成：tools/make_font.py —— 不要手改', '#include "fonts.h"', '']
for name, size in (('F12', 12), ('F16', 16)):
    s, n = build(name, size)
    out.append(s)
    out.append('')
    print(name, len(chars), 'glyphs', n, 'bytes')
open(os.path.join(ROOT, 'src', 'fonts.cpp'), 'w', encoding='utf-8').write('\n'.join(out))
open(os.path.join(ROOT, 'src', 'fonts.h'), 'w').write(
    '#pragma once\n#include "gfx.h"\nextern const Font F12;\nextern const Font F16;\n')
