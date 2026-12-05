// 极简 240x135 RGB565 帧缓冲绘图（不依赖任何库，电脑上也能跑模拟）
#pragma once
#include <stdint.h>

#define SW 240
#define SH 135

struct Spr { int16_t w, h; const uint16_t* px; const uint8_t* a; };

extern uint16_t FB[SW * SH];

struct Glyph { uint32_t cp; uint8_t adv; int8_t xo, yo; uint8_t w, h; uint32_t off; };
struct Font { const Glyph* g; uint16_t n; const uint8_t* bmp; uint8_t size; uint8_t ascent; };

static inline constexpr uint16_t RGB(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
uint16_t mix565(uint16_t d, uint16_t s, uint8_t a);

void gClear(uint16_t c);
void gCopy(const uint16_t* img);                               // 整屏贴图（房间背景）
void gFill(int x, int y, int w, int h, uint16_t c, uint8_t a = 255);
void gVGrad(int x, int y, int w, int h, uint16_t c0, uint16_t c1);
void gRound(int x, int y, int w, int h, int r, uint16_t c, uint8_t a = 255);
void gEllipse(int cx, int cy, int rx, int ry, uint16_t c, uint8_t a = 255);
void gCircle(int cx, int cy, int r, uint16_t c, uint8_t a = 255) ;
void gRing(int cx, int cy, int r, uint16_t c, uint8_t a = 255);
void gTri(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c, uint8_t a = 255);
// 贴图：alpha 整体透明度，tint/tintA 往某个颜色偏（表情叠加）
void gBlit(const Spr& s, int x, int y, uint8_t alpha = 255, uint16_t tint = 0, uint8_t tintA = 0);

enum { AL_L = 0, AL_C = 1, AL_R = 2 };
int gTextW(const Font& f, const char* s);
int gText(const Font& f, const char* s, int x, int y, uint16_t c, int align = AL_L);
