// 电脑端模拟：跑同一套 game.cpp，按脚本按键，导出截图 (PPM)
// g++ -O2 -std=c++17 -Isrc tools/sim.cpp src/game.cpp src/gfx.cpp src/fonts.cpp -o sim
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include "platform.h"
#include "gfx.h"

static uint32_t T = 0;
static bool lit = true;
uint32_t platMillis() { return T; }
uint32_t platRandomSeed() { return 12345; }
void platBacklight(bool on) { lit = on; }
void platTone(uint16_t, uint16_t) {}
static std::vector<uint8_t> saved;
bool platLoad(void* b, size_t n) { if (saved.size() != n) return false; memcpy(b, saved.data(), n); return true; }
void platSave(const void* b, size_t n) { saved.assign((const uint8_t*)b, (const uint8_t*)b + n); }
void platPresent(const uint16_t*) {}

static void shot(const char* name) {
  std::string p = std::string("shots/") + name + ".ppm";
  FILE* f = fopen(p.c_str(), "wb");
  fprintf(f, "P6\n%d %d\n255\n", SW, SH);
  for (int i = 0; i < SW * SH; i++) {
    uint16_t c = FB[i];
    uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  printf("shot %s @%u\n", name, T);
}

static void run(uint32_t ms) { for (uint32_t e = 0; e < ms; e += 10) { T += 10; gameLoop(); } }
static void key(Key k, char c = 0) { gameKey(k, c); run(40); }

int main() {
  gameInit();
  run(600); shot("00_help");
  key(K_OK); run(300); shot("01_main");
  key(K_RIGHT); key(K_RIGHT); run(100); shot("02_main_sel");
  key(K_CHAR, '1'); run(100); shot("03_food");
  key(K_DOWN); key(K_RIGHT); run(100); shot("04_food_sel");
  key(K_OK); run(400); shot("05_after_eat");
  run(2000);
  key(K_CHAR, '2'); run(1500); shot("06_bath");
  run(4000);
  key(K_CHAR, '5'); run(500); shot("07_pat");
  run(3000);
  key(K_CHAR, '3'); run(2000); shot("08_game_start");
  run(6000); shot("09_game_mid");
  key(K_UP); run(9000); shot("10_game_later");
  key(K_BACK); run(300); shot("11_game_end");
  run(2500); shot("12_back_main");
  key(K_CHAR, '6'); run(200); shot("13_status");
  key(K_CHAR, 'x'); key(K_CHAR, 'x'); run(100); shot("14_status_speed");
  key(K_BACK); run(100);
  // 把精力耗到能睡
  run(60000 * 3);
  key(K_CHAR, '4'); run(1200); shot("15_sleep");
  key(K_CHAR, '6'); key(K_BACK);
  // 600x 流速跑很久：变饿变脏 -> 难过/生病
  for (int i = 0; i < 40; i++) { run(30000); key(K_CHAR, 'z'); }
  run(800); shot("16_long_after");
  key(K_CHAR, '6'); run(200); shot("17_status_after");
  // 场景 2：重置存档，测睡觉
  key(K_CHAR, 'r'); key(K_CHAR, 'r'); run(100);
  key(K_CHAR, '6'); key(K_CHAR, 'x'); run(100); shot("18_status_60x"); key(K_BACK);
  for (int i = 0; i < 4; i++) { run(30000); key(K_CHAR, 'z'); }
  key(K_CHAR, '4'); run(1500); shot("19_sleep");
  run(4000); shot("20_sleep2");
  key(K_CHAR, '1'); run(300); shot("21_sleep_refuse");
  key(K_BACK); run(46000); printf("lit=%d\n", lit);
  return 0;
}
