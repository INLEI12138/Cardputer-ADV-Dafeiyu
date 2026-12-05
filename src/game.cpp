// 养大肥鱼 · Cardputer Adv 版 —— 游戏逻辑 + 横屏界面
// 数值和规则沿用 AI Passport 网页原型；画面重新排成 240x135 横屏
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "platform.h"
#include "gfx.h"
#include "fonts.h"
#include "assets.h"

// ---------------------------------------------------------------- 颜色
static const uint16_t C_BAR    = RGB(16, 50, 74);
static const uint16_t C_BAR2   = RGB(14, 42, 62);
static const uint16_t C_SLOT   = RGB(31, 74, 102);
static const uint16_t C_ACC    = RGB(255, 138, 61);
static const uint16_t C_ACCTX  = RGB(58, 22, 0);
static const uint16_t C_TXT    = RGB(231, 246, 251);
static const uint16_t C_TXT2   = RGB(156, 199, 216);
static const uint16_t C_PEACH  = RGB(255, 207, 171);
static const uint16_t C_INK    = RGB(23, 48, 64);
static const uint16_t C_PAPER  = RGB(255, 248, 238);
static const uint16_t C_LOW    = RGB(255, 90, 90);
static const uint16_t C_WHITE  = 0xFFFF;

// ---------------------------------------------------------------- 存档
struct Save {
  uint32_t magic;
  float full, clean, mood, energy;
  int32_t aff;
  float min;        // 游戏分钟数（从第 1 天 08:00 开始）
  float lowH;
  uint8_t asleep, sick, muted, pad;
};
static const uint32_t MAGIC = 0xDAFE1002;
static Save S;

// ---------------------------------------------------------------- 工具
static uint32_t rs = 1;
static uint32_t rnd() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static float frand() { return (rnd() & 0xFFFFFF) / 16777216.0f; }
static float clampf(float v) { return v < 0 ? 0 : v > 100 ? 100 : v; }
template <int N> static const char* pick(const char* const (&a)[N]) { return a[rnd() % N]; }

static int day() { return (int)(S.min / 1440) + 1; }
static int hour() { return (int)fmodf(S.min, 1440) / 60; }
static bool isNight() { int h = hour(); return h >= 22 || h < 7; }

static const char* const STAGE_NAME[4] = {"宝宝", "幼儿", "小学生", "中学生"};
static const int STAGE_DAY[4] = {0, 2, 6, 14};
static int stage() { int s = 0; for (int i = 0; i < 4; i++) if (day() - 1 >= STAGE_DAY[i]) s = i; return s; }

// ---------------------------------------------------------------- 台词
static const char* const L_HUNGRY[] = {"用户，我饿了…", "肚子咕咕叫", "想吃饭饭"};
static const char* const L_DIRTY[]  = {"身上黏黏的", "要洗香香"};
static const char* const L_TIRED[]  = {"好困呀…", "眼睛睁不开了"};
static const char* const L_SAD[]    = {"不开心", "用户陪我玩嘛"};
static const char* const L_SICK[]   = {"难受…", "头好晕"};
static const char* const L_NIGHT[]  = {"该睡觉了吧", "天黑了"};
static const char* const L_OK[]     = {"用户！", "今天也要开心哦", "用户在干嘛呀？", "咕噜咕噜～", "我是大肥鱼！", "嘿嘿"};
static const char* const L_PAT[]    = {"嘿嘿", "用户最好了", "再摸摸～"};

// ---------------------------------------------------------------- 运行时状态
enum View { V_HELP, V_MAIN, V_FOOD, V_GAME, V_STATUS, V_OFF };
static View view = V_HELP;
static int sel = 0, fsel = 0;
static char bub[64];
static int32_t bubT = 0, happyT = 0, idleT = 8000, bathT = 0, patT = 0, saveT = 0;
static uint32_t lastIn = 0, prevMs = 0, lastFrame = 0;
static int speed = 1;            // 调试：时间流速
static int resetArm = 0;         // 小档案里按两次 R 重置
static bool dirty = true;        // 有操作后尽快存档

static void say(const char* t) { strncpy(bub, t, sizeof(bub) - 1); bub[sizeof(bub) - 1] = 0; bubT = 4000; }
static void happy() { happyT = 1500; }

static void beep(uint16_t f, uint16_t ms) { if (!S.muted) platTone(f, ms); }

// ---------------------------------------------------------------- 存取
static void fresh() {
  memset(&S, 0, sizeof(S));
  S.magic = MAGIC; S.full = S.clean = S.mood = S.energy = 80; S.min = 8 * 60;
}
static void saveNow() { platSave(&S, sizeof(S)); dirty = false; saveT = 0; }

// ---------------------------------------------------------------- 时间流逝（m = 游戏分钟）
static void tick(float m) {
  float h = m / 60;
  S.min += m;
  if (S.asleep) {
    S.energy = clampf(S.energy + 15 * h); S.full = clampf(S.full - 2 * h); S.clean = clampf(S.clean - 1 * h);
    if (S.energy >= 100 && !isNight()) { S.asleep = 0; say("睡饱啦！"); dirty = true; }
  } else {
    S.full = clampf(S.full - 6 * h); S.clean = clampf(S.clean - 4 * h);
    S.energy = clampf(S.energy - (isNight() ? 8 : 5) * h);
    float md = 3;
    if (S.full < 30) md += 3;
    if (S.clean < 30) md += 2;
    if (S.energy < 20) md += 2;
    if (S.sick) md += 4;
    S.mood = clampf(S.mood - md * h);
  }
  if (S.full < 10 || S.clean < 10) {
    S.lowH += h;
    if (S.lowH > 4 && !S.sick) { S.sick = 1; say("呜…我好像生病了"); dirty = true; }
  } else S.lowH = 0;
  if (S.sick && S.full > 50 && S.clean > 50) { S.sick = 0; S.lowH = 0; say("病好啦！谢谢用户"); dirty = true; }
}

static void idleLine() {
  if (S.asleep) return;
  if (S.sick) return say(pick(L_SICK));
  if (S.full < 30) return say(pick(L_HUNGRY));
  if (S.clean < 30) return say(pick(L_DIRTY));
  if (S.energy < 25) return say(pick(L_TIRED));
  if (S.mood < 30) return say(pick(L_SAD));
  if (isNight() && frand() < .5f) return say(pick(L_NIGHT));
  say(pick(L_OK));
}

// ---------------------------------------------------------------- 食物
struct Food { const char* n; int full, mood, clean, aff, night; bool snack; const char* l1; const char* l2; };
static const Food FOODS[6] = {
  {"米线", 35, 5, 0, 0, 0, false, "一大碗！汤都喝光光", "呼噜呼噜～"},
  {"小鱼干", 10, 8, 0, 0, 0, true, "脆脆的！", "一袋能吃一下午"},
  {"烤串", 25, 8, -5, 0, 6, false, "夜宵摊的味道！", "人家不挑，除了烤鱼"},
  {"冰淇淋", 8, 15, 0, 0, 0, true, "大冬天也想吃！", "冰冰甜甜～"},
  {"泡面加蛋", 30, 12, 0, 2, 0, false, "用户煮的最好吃！", "还加了蛋！"},
  {"token", 20, 6, 0, 0, 0, false, "人家还是爱吃饭的呀", "token 就是白米饭嘛"},
};

static void eat(int i) {
  const Food& f = FOODS[i];
  view = V_MAIN;
  if (S.full > 90 && !f.snack) { S.mood = clampf(S.mood - 2); say("吃不下啦～"); beep(400, 80); dirty = true; return; }
  S.full = clampf(S.full + f.full);
  S.mood = clampf(S.mood + f.mood + (f.night && isNight() ? f.night : 0));
  if (f.clean) S.clean = clampf(S.clean + f.clean);
  if (f.aff) { S.aff += f.aff; if (S.aff > 999) S.aff = 999; }
  happy();
  say(S.full >= 100 && f.snack ? "零食是另一个胃！" : (rnd() & 1 ? f.l1 : f.l2));
  beep(1320, 60);
  dirty = true;
}

// ---------------------------------------------------------------- 小游戏：接 token
struct Item { float x; int row; bool bad, hit; };
static struct {
  int row, life, score;
  float el, sp, lastBad, flash, end;
  Item it[24]; int n;
} G;
static const int LANE_Y[3] = {44, 77, 110};
static const int GX = 24;   // 小人中心 x

static void startGame() {
  memset(&G, 0, sizeof(G));
  G.row = 1; G.life = 3; G.lastBad = -1e9f;
  view = V_GAME;
}

static void gameStep(float dt) {
  if (G.end > 0) {
    G.end -= dt;
    if (G.end <= 0) {
      S.mood = clampf(S.mood + G.score * 2); S.energy = clampf(S.energy - 12); S.aff += 3; if (S.aff > 999) S.aff = 999;
      happy(); say(G.score >= 10 ? "用户好厉害！" : "还想再玩～");
      view = V_MAIN; dirty = true;
    }
    return;
  }
  G.el += dt; G.sp -= dt; G.flash = G.flash - dt < 0 ? 0 : G.flash - dt;
  float lv = G.el / 60000; if (lv > 1) lv = 1;
  if (G.sp <= 0) {
    G.sp = 650 - 330 * lv;
    bool bad = G.el - G.lastBad > 1500 - 500 * lv && frand() < .16f + .08f * lv;
    if (bad) G.lastBad = G.el;
    if (G.n < 24) G.it[G.n++] = {250, (int)(rnd() % 3), bad, false};
  }
  for (int i = 0; i < G.n; i++) {
    Item& t = G.it[i];
    t.x -= dt * (.10f + .09f * lv);
    if (!t.hit && t.row == G.row && t.x < GX + 18 && t.x > GX - 16) {
      t.hit = true;
      if (t.bad) { G.life--; G.flash = 400; beep(220, 160); }
      else { G.score++; beep(2400, 25); }
    }
  }
  int k = 0;
  for (int i = 0; i < G.n; i++) if (G.it[i].x > -20 && !G.it[i].hit) G.it[k++] = G.it[i];
  G.n = k;
  if (G.life <= 0) { G.end = 1800; beep(523, 120); }
}

// ---------------------------------------------------------------- 动作
static const char* const ACT_CH[6] = {"饭", "澡", "玩", "睡", "摸", "看"};
static const char* const ACT_NM[6] = {"喂饭", "洗澡", "玩", "睡觉", "摸头", "状态"};

static void act(int i) {
  if (i == 5) { view = V_STATUS; resetArm = 0; return; }
  if (S.asleep && i != 3) { say("（呼…呼…）"); return; }
  dirty = true;
  switch (i) {
    case 0: view = V_FOOD; fsel = 0; break;
    case 1:
      S.clean = 100; bathT = 4500; beep(1000, 80);
      if (S.mood < 40) { S.mood = clampf(S.mood - 5); say("不要洗澡！"); }
      else { happy(); say("香香的～"); }
      break;
    case 2:
      if (S.energy < 20) { say("好累，不想玩"); return; }
      startGame(); break;
    case 3:
      if (S.asleep) {
        S.asleep = 0;
        if (S.energy < 40) { S.mood = clampf(S.mood - 8); say("还没睡够…"); } else say("早上好！");
      } else if (S.energy > 85 && !isNight()) say("还不困！");
      else { S.asleep = 1; say("用户晚安～"); beep(660, 120); }
      break;
    case 4:
      patT = 1400; S.mood = clampf(S.mood + 6); S.aff++; if (S.aff > 999) S.aff = 999;
      happy(); say(pick(L_PAT)); beep(1500, 40);
      break;
  }
}

// ---------------------------------------------------------------- 立绘
enum Expr { E_NORMAL, E_HAPPY, E_SAD, E_SICK };
static Expr expr() {
  if (S.sick) return E_SICK;
  if (happyT > 0) return E_HAPPY;
  if (S.mood < 30 || S.full < 20) return E_SAD;
  return E_NORMAL;
}

// 以脚底中心 (x, base) 画，返回头顶 y
static int drawGirl(const Spr& s, int x, int base, Expr e, uint32_t now) {
  int L = x - s.w / 2, T = base - s.h;
  uint16_t tint = 0; uint8_t ta = 0;
  if (e == E_SICK) { tint = RGB(140, 200, 110); ta = 72; }
  else if (e == E_SAD) { tint = RGB(70, 90, 140); ta = 46; }
  gBlit(s, L, T, 255, tint, ta);
  int fr = (now / 250) % 4;
  auto fx = [&](float k) { return L + (int)(s.w * k); };
  auto fy = [&](float k) { return T + (int)(s.h * k); };
  if (e == E_HAPPY) {
    gBlit(HEART_BIG, fx(.86f) - 5, fy(.12f) - fr * 2, 255);
    gBlit(HEART, fx(.10f) - 4, fy(.22f) - ((fr + 2) % 4) * 2, 210);
  } else if (e == E_SAD) {
    gEllipse(fx(.37f), fy(.55f) + fr, 1, 2, RGB(110, 195, 255));
  } else if (e == E_SICK) {
    int tw = s.w / 12 < 5 ? 5 : s.w / 12;
    gFill(fx(.5f) - 1, fy(.55f), tw, 2, C_WHITE, 220);
    gFill(fx(.5f) + tw - 3, fy(.55f), 2, 2, C_LOW);
    gEllipse(fx(.72f), fy(.32f), 1, 2, RGB(143, 212, 255));
  }
  return T;
}

// ---------------------------------------------------------------- 文字换行气泡
static int wrapLines(const char* s, int maxw, char out[][40], int maxl) {
  int n = 0, w = 0; char* o = out[0]; o[0] = 0; int ol = 0;
  const char* p = s;
  while (*p && n < maxl) {
    const char* q = p; uint8_t c = (uint8_t)*q;
    int len = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
    char ch[5]; memcpy(ch, p, len); ch[len] = 0;
    int cw = gTextW(F12, ch);
    if (w + cw > maxw && ol) { n++; if (n >= maxl) break; o = out[n]; o[0] = 0; ol = 0; w = 0; }
    if (ol + len < 39) { memcpy(o + ol, ch, len + 1); ol += len; }
    w += cw; p += len;
  }
  return n + (ol ? 1 : 0);
}

static void drawBubble(int ax, int ay) {
  // ax, ay：气泡尾巴指向的点（头部右上），气泡放在它右上方
  char ls[3][40];
  int n = wrapLines(bub, 72, ls, 3);
  int w = 0; for (int i = 0; i < n; i++) { int t = gTextW(F12, ls[i]); if (t > w) w = t; }
  w += 10; int h = n * 14 + 5;
  int x = ax + 6, y = ay - h / 2;
  if (x + w > 237) x = 237 - w;
  if (y < 17) y = 17;
  if (y + h > 116) y = 116 - h;
  gRound(x, y, w, h, 5, C_WHITE, 240);
  int ty = y + h / 2;
  if (ty > ay + 6) ty = ay + 6;
  gTri(x + 1, ty - 4, x + 1, ty + 3, x - 5, ty + 2, C_WHITE, 240);
  for (int i = 0; i < n; i++) gText(F12, ls[i], x + 5, y + 3 + i * 14, C_INK);
}

// ---------------------------------------------------------------- 画面：主界面
static void drawTopBar() {
  gFill(0, 0, SW, 14, C_BAR, 225);
  char t[32];
  snprintf(t, sizeof(t), "第%d天 %02d:%02d", day(), hour(), (int)fmodf(S.min, 60));
  gText(F12, t, 3, 0, C_TXT);
  const char* lab[4] = {"饱", "洁", "乐", "力"};
  float val[4] = {S.full, S.clean, S.mood, S.energy};
  uint16_t col[4] = {RGB(255, 179, 71), RGB(111, 211, 255), RGB(255, 127, 163), RGB(155, 227, 107)};
  for (int i = 0; i < 4; i++) {
    int x = 104 + i * 34;
    gText(F12, lab[i], x, 0, C_TXT2);
    gRound(x + 13, 5, 18, 5, 2, C_SLOT);
    int w = (int)(18 * val[i] / 100); if (w < 2) w = 2;
    gRound(x + 13, 5, w, 5, 2, val[i] < 25 ? C_LOW : col[i]);
  }
}

static void drawStageTag() {
  char t[24];
  snprintf(t, sizeof(t), "%s%s", STAGE_NAME[stage()], S.sick ? "·生病" : S.asleep ? "·睡觉" : "");
  int w = gTextW(F12, t) + 8;
  gRound(2, 16, w, 14, 4, C_BAR, 170);
  gText(F12, t, 6, 16, S.sick ? RGB(200, 255, 170) : C_PEACH);
}

static void drawActBar() {
  gFill(0, 118, SW, 17, C_BAR2, 235);
  for (int i = 0; i < 6; i++) {
    int x = 2 + i * 40, on = i == sel;
    gRound(x, 120, 36, 14, 4, on ? C_ACC : C_SLOT);
    if (on) gText(F12, ACT_NM[i], x + 18, 120, C_ACCTX, AL_C);
    else {
      char d[2] = {(char)('1' + i), 0};
      gText(F12, d, x + 7, 120, C_TXT2);
      gText(F12, ACT_CH[i], x + 15, 120, C_TXT);
    }
  }
}

static const int SLX = 8, SLY = 40;   // 睡觉立绘左上角（床在左边）
static void drawSleeping(uint32_t now) {
  gFill(0, 14, SW, 104, RGB(10, 14, 50), 110);
  float br = sinf(now / 700.0f);
  // 躺在床上（头朝右），被子从左边盖到腰，露出上半身和脸
  int sx = SLX, sy = SLY + (int)lroundf(br * 0.6f);
  gBlit(SLEEP, sx, sy, 255, RGB(20, 30, 80), 30);
  int bw = SLEEP.w * 46 / 100 + sx, by = sy + 14 + (int)lroundf(br), bh = SLEEP.h - 16;
  gRound(-8, by - 1, bw + 9, bh + 2, 9, RGB(125, 148, 220));          // 描边
  gRound(-8, by, bw + 8, bh, 8, RGB(240, 243, 255));
  gVGrad(0, by + 9, bw - 6, bh - 12, RGB(236, 240, 255), RGB(198, 210, 244));
  gRound(bw - 7, by + 2, 6, bh - 4, 3, C_WHITE);                         // 翻边
  int kx = bw / 2 - 2, ky = by + bh / 2 + 2;                             // 蝴蝶结
  gTri(kx, ky, kx - 5, ky - 3, kx - 5, ky + 3, RGB(74, 104, 200));
  gTri(kx, ky, kx + 5, ky - 3, kx + 5, ky + 3, RGB(74, 104, 200));
  gCircle(kx, ky, 1, RGB(74, 104, 200));
  int z = (now / 600) % 3;
  int zx = sx + SLEEP.w - 4, zy = sy - 2;
  uint16_t zc = RGB(223, 232, 255);
  gText(F12, "Z", zx, zy - z * 2, zc);
  if (z > 0) gText(F12, "z", zx + 9, zy - 8 - z, zc);
  if (z > 1) gText(F12, "z", zx + 16, zy - 15, zc);
}

static void drawBath(uint32_t now) {
  const Spr& s = *GIRL[stage()];
  int tubTop = 118 - TUB.h;
  drawGirl(s, 120, tubTop + 4 + (int)(s.h * 0.42f), E_HAPPY, now);
  gBlit(TUB, 120 - TUB.w / 2, tubTop);
  for (int i = 0; i < 6; i++) {
    float t = fmodf(now / 1400.0f + i / 6.0f, 1.0f);
    int bx = 84 + i * 13 + (int)(sinf(t * 6 + i) * 3);
    int by = tubTop + 4 - (int)(t * 60);
    if (by > 16) gRing(bx, by, 1 + i % 3, C_WHITE, 200);
  }
}

static void drawMain(uint32_t now) {
  gCopy(BG);
  int st = stage();
  const Spr& s = *GIRL[st];
  const int FOOT = 113;
  int headX = 120, headY = 40;
  if (S.asleep) {
    drawSleeping(now);
    headX = SLX + SLEEP.w + 22; headY = 40;
  } else if (bathT > 0) {
    drawBath(now);
    headX = 120 + s.w / 4; headY = 118 - TUB.h - s.h / 2 + 4;
  } else {
    int bob = happyT > 0 ? -(int)(fabsf(sinf(now / 120.0f)) * 5) : (int)lroundf(sinf(now / 400.0f) * 2);
    gEllipse(120, FOOT, s.w * 3 / 10, 3, 0, 50);
    int top = drawGirl(s, 120, FOOT + bob, expr(), now);
    headX = 120 + s.w / 3; headY = top + s.h / 5;
    if (patT > 0) {
      float t = 1 - patT / 1400.0f, w = sinf(t * (float)M_PI * 4);
      int hx = 120 + (int)(w * 7) - HAND.w / 2;
      int hy = top + (int)(s.h * 0.16f) - HAND.h + 6 + (int)(fabsf(cosf(t * (float)M_PI * 4)) * 2);
      gBlit(HAND, hx, hy);
    }
  }
  if (bubT > 0) drawBubble(headX, headY);
  drawTopBar();
  drawStageTag();
  drawActBar();
}

// ---------------------------------------------------------------- 画面：食物菜单
static void drawFood(uint32_t now) {
  drawMain(now);
  gFill(0, 14, SW, 104, 0, 110);
  gRound(10, 16, 220, 101, 8, C_PAPER);
  gText(F16, "今天吃什么？", 18, 19, C_INK);
  const Food& f = FOODS[fsel];
  char t[48];
  int o = snprintf(t, sizeof(t), "饱+%d 乐+%d", f.full, f.mood + (f.night && isNight() ? f.night : 0));
  if (f.aff) o += snprintf(t + o, sizeof(t) - o, " 亲+%d", f.aff);
  if (f.clean) snprintf(t + o, sizeof(t) - o, " 洁%d", f.clean);
  gText(F12, t, 222, 22, RGB(138, 106, 80), AL_R);
  for (int i = 0; i < 6; i++) {
    int c = i % 2, r = i / 2, on = i == fsel;
    int x = 16 + c * 106, y = 40 + r * 25;
    gRound(x, y, 102, 23, 6, on ? C_ACC : RGB(241, 230, 214));
    gRound(x + 2, y + 2, 19, 19, 4, on ? RGB(255, 226, 204) : C_PAPER);
    gBlit(*FOOD_ICON[i], x + 2, y + 2);
    char d[2] = {(char)('1' + i), 0};
    gText(F12, d, x + 26, y + 5, on ? C_ACCTX : RGB(160, 130, 100));
    gText(F12, FOODS[i].n, x + 35, y + 5, on ? C_ACCTX : C_INK);
    if (FOODS[i].snack) gText(F12, "零食", x + 98, y + 5, on ? C_ACCTX : RGB(190, 150, 110), AL_R);
  }
  // 底栏换成按键提示
  gFill(0, 118, SW, 17, C_BAR2);
  gText(F12, "方向键选  Enter吃  1-6直接吃  Esc返回", 120, 120, C_TXT2, AL_C);
}

// ---------------------------------------------------------------- 画面：小游戏
static void drawGame(uint32_t now) {
  gVGrad(0, 0, SW, SH, RGB(94, 195, 232), RGB(31, 111, 168));
  if (G.flash > 0) gFill(0, 0, SW, SH, RGB(255, 0, 0), 60);
  for (int i = 0; i < 3; i++) gFill(0, LANE_Y[i] + 12, SW, 1, C_WHITE, 50);
  // 小人：被撞时偏暗，其他时候开心
  const Spr& s = GIRL_GAME;
  gBlit(s, GX - s.w / 2, LANE_Y[G.row] + 13 - s.h, 255, RGB(70, 90, 140), G.flash > 0 ? 70 : 0);
  for (int i = 0; i < G.n; i++) {
    const Item& t = G.it[i];
    int y = LANE_Y[t.row];
    if (t.bad) gBlit(PUFFER, (int)t.x - PUFFER.w / 2, y - PUFFER.h / 2);
    else {
      const Spr& c = *COIN[((now / 120) + (int)(t.x / 20)) % 4];
      gBlit(c, (int)t.x - c.w / 2, y - c.h / 2);
    }
  }
  gFill(0, 0, SW, 17, C_BAR2, 200);
  char t[24]; snprintf(t, sizeof(t), "token %d", G.score);
  gText(F12, t, 6, 1, C_WHITE);
  for (int i = 0; i < 3; i++) gBlit(HEART_BIG, 224 - i * 15, 3, i < G.life ? 255 : 70);
  if (G.el < 3500 && G.end <= 0) gText(F12, "上下键换行  接 token  躲河豚", 120, 121, C_WHITE, AL_C);
  if (G.end > 0) {
    gRound(45, 42, 150, 52, 10, C_WHITE, 242);
    snprintf(t, sizeof(t), "吃到 %d 个 token！", G.score);
    gText(F16, t, 120, 50, C_INK, AL_C);
    snprintf(t, sizeof(t), "心情 +%d", G.score * 2);
    gText(F12, t, 120, 72, RGB(200, 90, 40), AL_C);
  }
}

// ---------------------------------------------------------------- 画面：小档案
static void drawStatus(uint32_t now) {
  gClear(C_BAR);
  gText(F16, "大肥鱼的小档案", 8, 3, C_PEACH);
  const Spr& s = *GIRL[stage()];
  gEllipse(188, 128, s.w * 3 / 10, 3, 0, 60);
  drawGirl(s, 188, 128, S.asleep ? E_NORMAL : expr(), now);
  const char* lab[8] = {"阶段", "年龄", "饱腹", "清洁", "心情", "精力", "亲密度", "状态"};
  char v[8][24];
  snprintf(v[0], 24, "%s", STAGE_NAME[stage()]);
  snprintf(v[1], 24, "第 %d 天", day());
  snprintf(v[2], 24, "%d", (int)lroundf(S.full));
  snprintf(v[3], 24, "%d", (int)lroundf(S.clean));
  snprintf(v[4], 24, "%d", (int)lroundf(S.mood));
  snprintf(v[5], 24, "%d", (int)lroundf(S.energy));
  snprintf(v[6], 24, "%d", (int)S.aff);
  snprintf(v[7], 24, "%s", S.sick ? "生病了" : S.asleep ? "睡觉中" : "精神");
  // 两列：左列 阶段/年龄/亲密度/状态，右列 四项数值
  const int L[4] = {0, 1, 6, 7}, R[4] = {2, 3, 4, 5};
  for (int k = 0; k < 4; k++) {
    int y = 26 + k * 16;
    gText(F12, lab[L[k]], 8, y, C_TXT2);
    gText(F12, v[L[k]], 48, y, C_WHITE);
    gText(F12, lab[R[k]], 100, y, C_TXT2);
    gText(F12, v[R[k]], 128, y, C_WHITE);
  }
  char t[40];
  if (resetArm) gText(F12, "再按一次 R 重置存档", 8, 94, C_LOW);
  else {
    snprintf(t, sizeof(t), "时间流速 %d×（X 切换）", speed);
    gText(F12, t, 8, 94, speed > 1 ? C_PEACH : C_TXT2);
  }
  gText(F12, S.muted ? "声音：关（M 切换）" : "声音：开（M 切换）", 8, 108, C_TXT2);
  gText(F12, "Esc 返回", 8, 121, C_TXT2);
}

// ---------------------------------------------------------------- 画面：说明
static void drawHelp(uint32_t now) {
  gCopy(BG);
  gFill(0, 0, SW, SH, C_BAR, 215);
  gText(F16, "养大肥鱼", 8, 4, C_PEACH);
  const Spr& s = *GIRL[stage()];
  drawGirl(s, 196, 130, E_HAPPY, now);
  struct { const char* k; const char* d; } L[] = {
    {", /  ; .", "方向键 选动作"},
    {"Enter", "执行"},
    {"1 - 6", "直接选动作/食物"},
    {"Esc", "返回 / 结束小游戏"},
    {"H", "看这页说明"},
  };
  for (int i = 0; i < 5; i++) {
    int y = 26 + i * 16;
    int kw = gTextW(F12, L[i].k) + 8;
    gRound(8, y, kw, 14, 3, C_SLOT);
    gText(F12, L[i].k, 12, y, RGB(255, 230, 150));
    gText(F12, L[i].d, 8 + kw + 5, y, C_TXT);
  }
  if ((now / 500) & 1) gText(F12, "按任意键开始", 8, 114, RGB(255, 240, 120));
}

// ---------------------------------------------------------------- 输入
void gameKey(Key k, char c) {
  lastIn = platMillis();
  if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
  if (view == V_OFF) { view = V_MAIN; platBacklight(true); return; }
  if (view == V_HELP) { view = V_MAIN; return; }

  if (view == V_STATUS) {
    if (c == 'x') { speed = speed == 1 ? 60 : speed == 60 ? 600 : 1; resetArm = 0; return; }
    if (c == 'm') { S.muted = !S.muted; dirty = true; return; }
    if (c == 'r') {
      if (resetArm) { fresh(); saveNow(); say("用户好！我是大肥鱼～"); view = V_MAIN; resetArm = 0; }
      else resetArm = 1;
      return;
    }
    view = V_MAIN; resetArm = 0; return;
  }

  if (view == V_FOOD) {
    if (k == K_BACK) { view = V_MAIN; return; }
    if (k == K_LEFT || k == K_RIGHT) { fsel ^= 1; beep(2000, 8); return; }
    if (k == K_UP) { fsel = (fsel + 4) % 6; beep(2000, 8); return; }
    if (k == K_DOWN) { fsel = (fsel + 2) % 6; beep(2000, 8); return; }
    if (k == K_OK) { eat(fsel); return; }
    if (c >= '1' && c <= '6') { eat(c - '1'); return; }
    return;
  }

  if (view == V_GAME) {
    if (G.end > 0) return;
    if (k == K_UP && G.row > 0) G.row--;
    else if (k == K_DOWN && G.row < 2) G.row++;
    else if (k == K_BACK) G.life = 0;
    return;
  }

  // 主界面
  if (k == K_LEFT || k == K_UP) { sel = (sel + 5) % 6; beep(2000, 8); }
  else if (k == K_RIGHT || k == K_DOWN) { sel = (sel + 1) % 6; beep(2000, 8); }
  else if (k == K_OK) act(sel);
  else if (c >= '1' && c <= '6') { sel = c - '1'; act(sel); }
  else if (c == 'h') view = V_HELP;
}

// ---------------------------------------------------------------- 主循环
void gameInit() {
  rs = platRandomSeed() | 1;
  if (!platLoad(&S, sizeof(S)) || S.magic != MAGIC) { fresh(); say("用户好！我是大肥鱼～"); saveNow(); }
  else say(S.asleep ? "（呼…呼…）" : "用户回来啦！");
  prevMs = lastIn = platMillis();
  view = V_HELP;
}

void gameLoop() {
  uint32_t now = platMillis();
  int32_t dt = (int32_t)(now - prevMs);
  if (dt < 0) dt = 0;
  if (dt > 200) dt = 200;
  prevMs = now;
  if (view != V_HELP) tick(dt / 60000.0f * speed);
  bubT -= dt; happyT -= dt; bathT -= dt; patT -= dt; idleT -= dt; saveT += dt;
  if (idleT <= 0) { idleT = 22000 + (int32_t)(rnd() % 10000); if (view == V_MAIN && bubT <= 0) idleLine(); }
  if (view == V_GAME) gameStep((float)dt);
  if (view != V_GAME && view != V_OFF && now - lastIn > 45000) { view = V_OFF; platBacklight(false); if (dirty) saveNow(); }
  // 存档：有操作 20 秒后存一次，平时每 3 分钟存一次（数值一直在衰减）
  if ((dirty && saveT > 20000) || saveT > 180000) saveNow();

  if (view == V_OFF) return;
  if (now - lastFrame < 33) return;
  lastFrame = now;
  switch (view) {
    case V_HELP: drawHelp(now); break;
    case V_FOOD: drawFood(now); break;
    case V_GAME: drawGame(now); break;
    case V_STATUS: drawStatus(now); break;
    default: drawMain(now); break;
  }
  platPresent(FB);
}
