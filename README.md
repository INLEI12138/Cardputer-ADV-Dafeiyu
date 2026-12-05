# 养大肥鱼 · M5Stack Cardputer ADV 电子宠物

仓库地址：https://github.com/INLEI12138/Cardputer-ADV-Dafeiyu

在 Cardputer ADV 上养一只蓝色鲸鱼女孩「大肥鱼」：喂饭、洗澡、陪她玩接 token 小游戏、哄她睡觉、摸摸头。全中文界面，纯离线，键盘操作。
她不会死——照顾不好只会饿、脏、闹脾气、生病，喂饱洗干净就会好。

<p>
  <img src="docs/01_main.png" width="360">
  <img src="docs/04_food_sel.png" width="360">
</p>
<p>
  <img src="docs/06_bath.png" width="360">
  <img src="docs/09_game_mid.png" width="360">
</p>
<p>
  <img src="docs/20_sleep2.png" width="360">
  <img src="docs/13_status.png" width="360">
</p>

> 截图是在电脑上用同一套绘图代码模拟生成的（tools/sim.cpp）。

## 玩法

- **四项状态**：饱腹、清洁、心情、精力（0–100），随时间下降；夜里（22:00–07:00）更容易困
- **喂饭**：米线、小鱼干、烤串、冰淇淋、泡面加蛋、token 六样；吃饱了正餐会拒吃，零食照吃
- **洗澡**：清洁回满；心情太差会闹脾气
- **玩**：接 token 小游戏，三条命，躲开河豚，越玩越快；结算加心情和亲密度
- **睡觉**：躺到床上，房间变暗；精力满了白天会自己醒
- **摸头**：心情 +6，亲密度 +1
- **成长**：第 0 / 2 / 6 / 14 天 → 宝宝 / 幼儿 / 小学生 / 中学生，个子会长高
- **生病**：饱腹或清洁低于 10 持续 4 小时就会生病，两项都喂到 50 以上自愈
- 存档在设备里，断电不丢；45 秒不按键自动熄屏

## 安装

### 方法一：Launcher（推荐）
1. 下载 [`bin/DaFeiYu.bin`](bin/DaFeiYu.bin) 放到 SD 卡
2. 在 Cardputer 上用 [Launcher](https://github.com/bmorcelli/Launcher) 选择该文件安装

### 方法二：整包烧录（M5Burner / esptool）
[`bin/DaFeiYu-merged.bin`](bin/DaFeiYu-merged.bin) 包含 bootloader + 分区表 + 程序，从地址 `0x0` 烧录：

```bash
esptool.py --chip esp32s3 write_flash 0x0 DaFeiYu-merged.bin
```

### 方法三：自己编译
需要 [PlatformIO](https://platformio.org/)：

```bash
pio run -t upload
```

依赖：M5Cardputer ≥ 1.1、M5Unified、M5GFX（自动下载）。

## 按键

| 按键 | 作用 |
|---|---|
| `,` `/` 或 `;` `.` | 方向键：选动作 / 选食物 / 小游戏换行 |
| OK（回车）、空格、侧面 G0 键 | 执行 |
| `1`–`6` | 直接执行对应动作；食物菜单里直接吃第几样 |
| `Esc`（`` ` ``）/ DEL | 返回；小游戏里提前结束 |
| `H` | 按键说明 |
| 小档案里 `X` | 时间流速 1× / 60× / 600×（试玩用） |
| 小档案里 `M` | 声音开关 |
| 小档案里连按两次 `R` | 重置存档 |

## 说明

- Cardputer 没有 RTC，关机期间游戏时间不走，开机后从存档继续。
- 立绘、房间背景来自作者自己的角色设定图；字库是思源黑体（Noto Sans CJK，SIL OFL）12/16px 子集。

## 代码结构

| 文件 | 内容 |
|---|---|
| `src/game.cpp` | 状态机、数值衰减、动作、食物、小游戏、全部画面 |
| `src/gfx.cpp` | 240×135 帧缓冲绘图：抗锯齿圆角/椭圆、带 alpha 贴图、4bpp 中文字 |
| `src/main.cpp` | Cardputer 硬件：键盘、屏幕、喇叭、NVS 存档 |
| `src/assets.h` | 生成的图片数据（`tools/make_assets.py`，需要原始素材包） |
| `src/fonts.cpp` | 生成的字库（`tools/make_font.py`，扫描源码里用到的字） |
| `tools/sim.cpp` | 电脑端模拟器，按脚本按键并导出截图 |

## 许可

代码采用 MIT 许可。角色形象和美术素材归作者所有，请勿另作他用。
