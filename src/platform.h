// 硬件相关接口：固件里由 main.cpp 实现，电脑模拟由 tools/sim.cpp 实现
#pragma once
#include <stdint.h>
#include <stddef.h>

enum Key { K_NONE, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_CHAR };

uint32_t platMillis();
uint32_t platRandomSeed();
void platPresent(const uint16_t* fb);      // 把 240x135 帧缓冲推到屏幕
void platBacklight(bool on);
void platTone(uint16_t freq, uint16_t ms);
bool platLoad(void* buf, size_t len);
void platSave(const void* buf, size_t len);

// 游戏核心
void gameInit();
void gameKey(Key k, char c);               // K_CHAR 时 c 是字符
void gameLoop();                            // 每 ~10ms 调一次
