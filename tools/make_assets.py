#!/usr/bin/env python3
"""把交接包里的素材转换成 Cardputer Adv (240x135) 用的 C 数组 -> src/assets.h

用法: python3 tools/make_assets.py <交接包 dafeiyu-pet 目录>
"""
import sys, os
from PIL import Image

SRC = sys.argv[1] if len(sys.argv) > 1 else '../handoff/dafeiyu-pet'
OUT = os.path.join(os.path.dirname(__file__), '..', 'src', 'assets.h')
A = lambda *p: os.path.join(SRC, 'assets', *p)

# 成长阶段立绘高度（宝宝/幼儿/小学生/中学生）
STAGE_H = [64, 72, 82, 92]
GAME_H = 30          # 小游戏里的小人
SLEEP_H = 56         # 睡觉版（旋转前的高度，转完是宽度）


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def resize_rgba(im, size):
    """预乘 alpha 再缩放，避免透明边缘发白/发黑"""
    im = im.convert('RGBA')
    pre = Image.new('RGBA', im.size)
    px = im.load(); pp = pre.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            pp[x, y] = (r * a // 255, g * a // 255, b * a // 255, a)
    pre = pre.resize(size, Image.LANCZOS)
    out = Image.new('RGBA', size)
    p2 = pre.load(); o = out.load()
    for y in range(size[1]):
        for x in range(size[0]):
            r, g, b, a = p2[x, y]
            if a == 0:
                o[x, y] = (0, 0, 0, 0)
            else:
                o[x, y] = (min(255, r * 255 // a), min(255, g * 255 // a), min(255, b * 255 // a), a)
    return out


def fit_h(im, h):
    im = im.convert('RGBA')
    im = im.crop(im.getbbox())
    w = max(1, round(im.width * h / im.height))
    return resize_rgba(im, (w, h))


def fit_w(im, w):
    im = im.convert('RGBA')
    im = im.crop(im.getbbox())
    h = max(1, round(im.height * w / im.width))
    return resize_rgba(im, (w, h))


lines = ['// 自动生成：tools/make_assets.py —— 不要手改（只在 game.cpp 里 include 一次）', '#pragma once', '#include "gfx.h"', '']
total = 0


def emit_arr(name, ctype, data, per=24):
    global total
    total += len(data) * (2 if ctype == 'uint16_t' else 1)
    lines.append(f'static const {ctype} {name}[{len(data)}] = {{')
    fmt = (lambda v: f'0x{v:04X}') if ctype == 'uint16_t' else (lambda v: str(v))
    for i in range(0, len(data), per):
        lines.append('  ' + ','.join(fmt(v) for v in data[i:i + per]) + ',')
    lines.append('};')


def emit_spr(name, im):
    im = im.convert('RGBA')
    w, h = im.size
    px, al = [], []
    for r, g, b, a in im.get_flattened_data():
        px.append(rgb565(r, g, b) if a else 0)
        al.append(a)
    emit_arr(name + '_px', 'uint16_t', px)
    emit_arr(name + '_a', 'uint8_t', al, 40)
    lines.append(f'static const Spr {name} = {{{w}, {h}, {name}_px, {name}_a}};')
    lines.append('')
    return im


# ---- 背景：原图裁 16:9，铺满 240x135，鲸鱼地毯中心在 (120, ~110)
bg = Image.open(A('source', 'room_background_original.png')).convert('RGB')
W, H = bg.size
ch = int(W * 135 / 240)
top = min(272, H - ch)
bg = bg.crop((0, top, W, top + ch)).resize((240, 135), Image.LANCZOS)
emit_arr('BG', 'uint16_t', [rgb565(*p) for p in bg.get_flattened_data()])
lines.append('')

# ---- 立绘
girl = Image.open(A('processed', 'character_cutout_full.png'))
for i, h in enumerate(STAGE_H):
    emit_spr(f'GIRL{i}', fit_h(girl, h))
emit_spr('GIRL_GAME', fit_h(girl, GAME_H))
lines.append('static const Spr* const GIRL[4] = {&GIRL0, &GIRL1, &GIRL2, &GIRL3};')

# ---- 睡觉：闭眼版，顺时针转 90°，头朝右
sl = Image.open(A('rendered', 'character_sleeping_closed_eyes.png')).convert('RGBA')
sl = fit_h(sl, SLEEP_H).rotate(-90, expand=True)
emit_spr('SLEEP', sl)

# ---- 图标
R = lambda f: Image.open(A('rendered', f))
foods = ['mixian', 'fish', 'skewer', 'ice', 'noodle', 'token']
for f in foods:
    emit_spr('FOOD_' + f.upper(), resize_rgba(R(f'food_{f}_96.png'), (20, 20)))
lines.append('static const Spr* const FOOD_ICON[6] = {' + ','.join('&FOOD_' + f.upper() for f in foods) + '};')
emit_spr('PUFFER', resize_rgba(R('puffer_4x.png'), (22, 22)))
emit_spr('HEART', resize_rgba(R('heart_4x.png'), (9, 9)))
emit_spr('HEART_BIG', resize_rgba(R('heart_4x.png'), (11, 11)))
emit_spr('HAND', fit_w(R('pat_hand_4x.png'), 26))
emit_spr('TUB', fit_w(R('bathtub_4x.png'), 96))

# 金币旋转：横向压扁的 4 帧
coin = R('token_coin_4x.png').convert('RGBA')
for k, s in enumerate([1.0, 0.7, 0.35, 0.7]):
    w = max(4, round(18 * s))
    emit_spr(f'COIN{k}', resize_rgba(coin, (w, 18)))
lines.append('static const Spr* const COIN[4] = {&COIN0, &COIN1, &COIN2, &COIN3};')

with open(OUT, 'w') as f:
    f.write('\n'.join(lines) + '\n')
print(f'wrote {OUT}, {total/1024:.1f} KB of data')
for i, h in enumerate(STAGE_H):
    print('stage', i, fit_h(girl, h).size)
print('sleep', sl.size)
