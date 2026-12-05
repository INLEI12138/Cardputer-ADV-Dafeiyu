#include "gfx.h"
#include <string.h>

uint16_t FB[SW * SH];

uint16_t mix565(uint16_t d, uint16_t s, uint8_t a) {
  if (a == 255) return s;
  if (a == 0) return d;
  uint32_t ia = 255 - a;
  uint32_t r = (((s >> 11) & 31) * a + ((d >> 11) & 31) * ia + 127) / 255;
  uint32_t g = (((s >> 5) & 63) * a + ((d >> 5) & 63) * ia + 127) / 255;
  uint32_t b = ((s & 31) * a + (d & 31) * ia + 127) / 255;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static inline void px(int x, int y, uint16_t c, uint8_t a) {
  if ((unsigned)x >= SW || (unsigned)y >= SH) return;
  uint16_t& d = FB[y * SW + x];
  d = mix565(d, c, a);
}

void gClear(uint16_t c) { for (int i = 0; i < SW * SH; i++) FB[i] = c; }
void gCopy(const uint16_t* img) { memcpy(FB, img, sizeof(FB)); }

void gFill(int x, int y, int w, int h, uint16_t c, uint8_t a) {
  int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
  int x1 = x + w > SW ? SW : x + w, y1 = y + h > SH ? SH : y + h;
  for (int j = y0; j < y1; j++) {
    uint16_t* row = FB + j * SW;
    if (a == 255) for (int i = x0; i < x1; i++) row[i] = c;
    else for (int i = x0; i < x1; i++) row[i] = mix565(row[i], c, a);
  }
}

void gVGrad(int x, int y, int w, int h, uint16_t c0, uint16_t c1) {
  for (int j = 0; j < h; j++) gFill(x, y + j, w, 1, mix565(c0, c1, h > 1 ? j * 255 / (h - 1) : 0));
}

// 带抗锯齿边缘的圆角矩形（按像素到圆角圆心的距离算覆盖率）
void gRound(int x, int y, int w, int h, int r, uint16_t c, uint8_t a) {
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;
  for (int j = 0; j < h; j++) {
    int yy = y + j;
    if ((unsigned)yy >= SH) continue;
    for (int i = 0; i < w; i++) {
      int dx = 0, dy = 0;
      if (i < r) dx = r - i; else if (i >= w - r) dx = i - (w - r - 1);
      if (j < r) dy = r - j; else if (j >= h - r) dy = j - (h - r - 1);
      uint8_t cov = 255;
      if (dx && dy) {
        // 像素中心到圆心距离
        float fx = dx - 0.5f, fy = dy - 0.5f;
        float d2 = fx * fx + fy * fy, rr = (float)r;
        if (d2 > rr * rr) {
          float d = 0;  // 近似开方
          float t = d2; d = t; for (int k = 0; k < 5; k++) d = 0.5f * (d + t / d);
          float o = rr + 0.5f - d;
          if (o <= 0) continue;
          cov = (uint8_t)(o >= 1 ? 255 : o * 255);
        }
      }
      px(x + i, yy, c, (uint8_t)(cov * a / 255));
    }
  }
}

void gEllipse(int cx, int cy, int rx, int ry, uint16_t c, uint8_t a) {
  if (rx <= 0 || ry <= 0) return;
  for (int j = -ry; j <= ry; j++)
    for (int i = -rx; i <= rx; i++) {
      float u = (float)i / (rx + 0.5f), v = (float)j / (ry + 0.5f);
      float d = u * u + v * v;
      if (d > 1.0f) continue;
      uint8_t cov = d > 0.8f ? (uint8_t)((1.0f - d) / 0.2f * 255) : 255;
      px(cx + i, cy + j, c, (uint8_t)(cov * a / 255));
    }
}

void gCircle(int cx, int cy, int r, uint16_t c, uint8_t a) { gEllipse(cx, cy, r, r, c, a); }

void gRing(int cx, int cy, int r, uint16_t c, uint8_t a) {
  for (int j = -r - 1; j <= r + 1; j++)
    for (int i = -r - 1; i <= r + 1; i++) {
      float d2 = (float)(i * i + j * j);
      float d = d2; if (d2 > 0) { float t = d2; for (int k = 0; k < 5; k++) d = 0.5f * (d + t / d); }
      float o = 1.0f - (d > r ? d - r : r - d);
      if (o <= 0) continue;
      px(cx + i, cy + j, c, (uint8_t)(o * a));
    }
}

void gTri(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c, uint8_t a) {
  int minx = x0, maxx = x0, miny = y0, maxy = y0;
  int xs[3] = {x0, x1, x2}, ys[3] = {y0, y1, y2};
  for (int k = 1; k < 3; k++) {
    if (xs[k] < minx) minx = xs[k];
    if (xs[k] > maxx) maxx = xs[k];
    if (ys[k] < miny) miny = ys[k];
    if (ys[k] > maxy) maxy = ys[k];
  }
  for (int y = miny; y <= maxy; y++)
    for (int x = minx; x <= maxx; x++) {
      int e0 = (x1 - x0) * (y - y0) - (y1 - y0) * (x - x0);
      int e1 = (x2 - x1) * (y - y1) - (y2 - y1) * (x - x1);
      int e2 = (x0 - x2) * (y - y2) - (y0 - y2) * (x - x2);
      if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0)) px(x, y, c, a);
    }
}

void gBlit(const Spr& s, int x, int y, uint8_t alpha, uint16_t tint, uint8_t tintA) {
  for (int j = 0; j < s.h; j++) {
    int yy = y + j;
    if ((unsigned)yy >= SH) continue;
    const uint16_t* sp = s.px + j * s.w;
    const uint8_t* sa = s.a + j * s.w;
    uint16_t* row = FB + yy * SW;
    for (int i = 0; i < s.w; i++) {
      int xx = x + i;
      if ((unsigned)xx >= SW) continue;
      uint8_t a = sa[i];
      if (!a) continue;
      if (alpha != 255) a = (uint8_t)(a * alpha / 255);
      uint16_t c = sp[i];
      if (tintA) c = mix565(c, tint, tintA);
      row[xx] = mix565(row[xx], c, a);
    }
  }
}

// ---------------------------------------------------------------- 文字
static uint32_t nextCp(const char*& s) {
  uint8_t c = (uint8_t)*s++;
  if (c < 0x80) return c;
  int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
  uint32_t cp = c & (0x3F >> n);
  while (n-- && *s) cp = (cp << 6) | ((uint8_t)*s++ & 0x3F);
  return cp;
}

static const Glyph* findG(const Font& f, uint32_t cp) {
  int lo = 0, hi = f.n - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    if (f.g[m].cp == cp) return &f.g[m];
    if (f.g[m].cp < cp) lo = m + 1; else hi = m - 1;
  }
  return nullptr;
}

int gTextW(const Font& f, const char* s) {
  int w = 0;
  while (*s) {
    const Glyph* g = findG(f, nextCp(s));
    w += g ? g->adv : f.size / 2;
  }
  return w;
}

int gText(const Font& f, const char* s, int x, int y, uint16_t c, int align) {
  if (align != AL_L) { int w = gTextW(f, s); x -= align == AL_C ? w / 2 : w; }
  int base = y + f.ascent;
  while (*s) {
    const Glyph* g = findG(f, nextCp(s));
    if (!g) { x += f.size / 2; continue; }
    const uint8_t* b = f.bmp + g->off;
    for (int j = 0; j < g->h; j++)
      for (int i = 0; i < g->w; i++) {
        int k = j * g->w + i;
        uint8_t v = (b[k >> 1] >> ((k & 1) ? 0 : 4)) & 15;
        if (v) px(x + g->xo + i, base + g->yo + j, c, v * 17);
      }
    x += g->adv;
  }
  return x;
}
