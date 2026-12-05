// 养大肥鱼 · M5Stack Cardputer Adv 固件入口（硬件相关部分）
#include <M5Cardputer.h>
#include <Preferences.h>
#include "platform.h"
#include "gfx.h"

static Preferences prefs;
static uint8_t brightness = 120;

uint32_t platMillis() { return millis(); }
uint32_t platRandomSeed() { return esp_random(); }

void platPresent(const uint16_t* fb) {
  M5Cardputer.Display.pushImage(0, 0, SW, SH, (const lgfx::rgb565_t*)fb);
}

void platBacklight(bool on) { M5Cardputer.Display.setBrightness(on ? brightness : 0); }

void platTone(uint16_t freq, uint16_t ms) { M5Cardputer.Speaker.tone(freq, ms); }

bool platLoad(void* buf, size_t len) {
  if (prefs.getBytesLength("s") != len) return false;
  return prefs.getBytes("s", buf, len) == len;
}

void platSave(const void* buf, size_t len) { prefs.putBytes("s", buf, len); }

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  // 新版 M5GFX 默认已是横屏，旧版需要 setRotation(1)
  if (M5Cardputer.Display.width() < M5Cardputer.Display.height()) M5Cardputer.Display.setRotation(1);
  uint8_t b = M5Cardputer.Display.getBrightness();
  if (b) brightness = b;
  M5Cardputer.Speaker.setVolume(70);
  prefs.begin("dafeiyu", false);
  gameInit();
}

void loop() {
  M5Cardputer.update();
  if (M5Cardputer.BtnA.wasPressed()) gameKey(K_OK, 0);   // 侧面 G0 键当确认
  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    auto st = M5Cardputer.Keyboard.keysState();
    if (st.enter || st.space) gameKey(K_OK, 0);
    else if (st.del) gameKey(K_BACK, 0);
    for (char c : st.word) {
      switch (c) {
        case ';': gameKey(K_UP, c); break;
        case '.': gameKey(K_DOWN, c); break;
        case ',': gameKey(K_LEFT, c); break;
        case '/': gameKey(K_RIGHT, c); break;
        case '`': gameKey(K_BACK, c); break;   // Esc 键
        case ' ': break;
        default: gameKey(K_CHAR, c); break;
      }
    }
  }
  gameLoop();
  delay(5);
}
