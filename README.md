# ⚡ PixelBox

基于 **ESP8266 (NodeMCU v2)** + **8×32 WS2812B 全彩点阵屏** 打造的独立桌面像素时钟与互动娱乐盒固件。

无需部署任何后端服务器，刷入后即可通过内置全中文 WebUI（支持 `http://pixelbox.local` 固定域名）或机身三颗实体按键完成全部交互控制，兼容常见 **AWTRIX 2.0 硬件底板**。

---

## ✨ 核心功能（7 大独立模式）

| 模式索引 | 模式名称 | 功能亮点 |
| :---: | :--- | :--- |
| `0` | **⏰ 炫彩时钟** | 4 种配色风格（彩虹/青色/琥珀/纯白）、居中 3×5 呼吸冒号、可选显示秒数、底部 7 段星期进度条（自动区分工作日/周末）、可切换 9 种像素图标的日期轮播 |
| `1` | **🐱 赛博宠物** | 像素猫待机眨眼、左右巡逻、发困/开心状态机；支持网页或按键**投喂小鱼干**与**摸头互动** |
| `2` | **✨ 炫酷动效** | 内置 5 种桌面氛围动画：代码雨、赛博火焰、彩虹极光、星空流星、16 段律动频谱 |
| `3` | **🍅 像素番茄钟** | 自定义专注/休息时长，预设 1/15/25/45 分钟快捷档位，顶部进度条 + 闪烁冒号提醒 |
| `4` | **💬 滚动弹幕** | 自定义常驻 ASCII 文本、9 种像素图标、彩虹/纯色配色与速度调节；支持 REST API 推送临时弹窗通知 |
| `5` | **🎨 手绘画板** | 8×32 网页实时像素画板，支持鼠标/触屏滑动批量涂色、油漆桶填充、橡皮擦、15 步撤销、4 套内置模板与掉电持久化保存 |
| `6` | **👾 复古游戏** | 内置 **贪吃蛇 / 恐龙跑酷 / 打砖块** 3 款 8-bit 小游戏，支持网页虚拟手柄、键盘 `WASD`/方向键以及实体按键游玩 |

### 🛠️ 工程与系统特性

- **实时 WebUI 2.0**：单页全中文控制面板，内置 8×32 点阵实时画面同步预览、高帧模式开关与信号强度状态。
- **硬件离线时钟 (RTC)**：开机自动扫描 I2C 总线，兼容 **DS1307 / DS3231** 离线时钟模块；断网开机也能精准走时，联网后通过 SNTP 自动校准写回。
- **夜间定时护眼**：支持跨午夜时段（如 `23:00 → 07:30`）自动降为微光或息屏，早晨自动恢复；夜间手动唤醒不抢控制权。
- **掉电安全存储**：采用 LittleFS **3 秒防抖延迟落盘 + 原子写入（`.tmp` → `.bak` → 正式文件）**，降低意外拔电导致配置损坏的概率并延长 Flash 寿命；启动阶段带软启动限流渐亮。
- **零门槛配网与救砖**：首次开机或断网自动拉起 `PixelBox-Setup` 热点并弹出 Captive Portal（`192.168.4.1`），支持网页扫描附近 2.4GHz Wi-Fi；随时**同时按住 左键 + 右键 3 秒**可强制重启配网热点。
- **灵活硬件适配**：支持 8 种 WS2812B 蛇形/逐行/旋转 180° 屏幕布局一键校准、GPIO 实时电平探测自定义三按键引脚、可选 DFPlayer Mini 串口音效以及 `/update` Wi-Fi 无线 OTA 升级。

---

## 🔌 硬件清单与默认引脚

### 推荐硬件
- 主控：**ESP8266 NodeMCU v2**（4MB Flash，如 CP2102 / CH340 版本）
- 屏幕：**8×32 WS2812B RGB 点阵屏**（256 颗灯珠）
- 供电：**5V / 2A 及以上**稳定 USB 电源
- 可选外设：3 颗轻触/触摸按键、DS1307 / DS3231 I2C 实时时钟模块、DFPlayer Mini 语音模块

### 默认引脚映射（兼容常见 AWTRIX 2.0 底板）

| 功能模块 | 默认引脚 | 说明 |
| :--- | :--- | :--- |
| WS2812B 点阵数据 (`DIN`) | `D2` (`GPIO4`) | 可在 [config.h](PixelBox/config.h) 中修改 `LED_PIN` |
| 实体左键 | `D0` (`GPIO16`) | 默认高电平触发，支持网页自定义改绑 |
| 实体中键 | `D4` (`GPIO2`) | 默认低电平触发，支持网页自定义改绑 |
| 实体右键 | `D8` (`GPIO15`) | 默认高电平触发，支持网页自定义改绑 |
| 硬件 RTC (`DS1307 / DS3231`) | 自动探测 | 开机自动扫描空闲 I2C 引脚（如 `SDA=D3/GPIO0`, `SCL=D1/GPIO5`） |
| DFPlayer Mini（可选，默认关闭） | `RX=D5 (GPIO14)` / `TX=D7 (GPIO13)` | 可在网页「硬件与系统」中开启与改绑 |

---

## 🚀 编译与烧录

### 环境依赖
- **开发板核心**：`esp8266:esp8266`（推荐 `3.1.2`）
- **第三方库**：
  - `Adafruit NeoPixel`（1.12+）
  - `ArduinoJson`（7.x）

### 方式一：Arduino IDE
1. 安装 ESP8266 开发板支持包，并在库管理器中安装 **Adafruit NeoPixel** 与 **ArduinoJson (v7)**。
2. 打开 [PixelBox/PixelBox.ino](PixelBox/PixelBox.ino)。
3. 开发板配置选择：
   - **Board**: `NodeMCU 1.0 (ESP-12E Module)`
   - **CPU Frequency**: `160 MHz`
   - **Flash Size**: `4MB (FS:1MB OTA:~1019KB)`
4. 连接 USB 串口后点击 **上传 (Upload)**。

### 方式二：Arduino CLI
```bash
# 1. 安装 ESP8266 核心与依赖库
arduino-cli core update-index --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core install esp8266:esp8266 --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli lib install "Adafruit NeoPixel" "ArduinoJson"

# 2. 编译固件
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2:xtal=160,eesz=4M1M ./PixelBox

# 3. 烧录到开发板（将 COM3 替换为实际串口，Linux/macOS 如 /dev/ttyUSB0）
arduino-cli upload -p COM3 --fqbn esp8266:esp8266:nodemcuv2:xtal=160,eesz=4M1M ./PixelBox
```

> 首次 USB 烧录完成后，后续更新固件可直接访问 `http://pixelbox.local/update` 上传编译生成的 `.bin` 文件实现 Wi-Fi 无线 OTA 升级。

---

## 📶 首次配网与使用

1. 接通 5V 电源，若未配置 Wi-Fi，设备会自动开启热点 **`PixelBox-Setup`**（无密码）。
2. 手机或电脑连接该热点后，浏览器通常会自动弹出配网页面；若未自动弹出，手动访问 `http://192.168.4.1`。
3. 点击「扫描附近 2.4G Wi-Fi」，选择你的 **2.4GHz** 网络并输入密码保存，设备将自动重启并联网。
4. 联网成功后，点阵屏会滚动显示局域网 IP 地址，同一局域网内访问 **`http://pixelbox.local`** 或该 IP 即可打开控制面板。
5. 若屏幕显示左右颠倒或花屏，在「硬件与系统 → 屏幕方向校准」中切换 8 种布局并保存即可。

---

## 🎮 实体按键说明

| 按键操作 | 触发效果 |
| :--- | :--- |
| **息屏时按任意键** | 立即亮屏唤醒（夜间模式中临时覆盖至次日） |
| **长按中键** | 切换到下一个模式 |
| **短按中键** | 番茄钟：暂停/继续；宠物：摸头；游戏：切换游戏/重开；其余模式：切换下一模式 |
| **短按左键 / 右键** | 时钟：切换配色 / 开关秒数；宠物：喂鱼 / 摸头；动效：切换特效；番茄钟：暂停 / 切换休息；弹幕：调暗 / 调亮；画板：切换预设模板；游戏：左 / 右控制 |
| **同时按住 左键 + 右键 3 秒** | 强制开启 `PixelBox-Setup` 配网热点（屏幕显示进度条） |

---

## 📡 常用 REST API

所有控制操作均可通过 HTTP 接口自动化调用（如接入 Home Assistant / 快捷指令）：

| 方法 & 路径 | 说明 | 请求体示例 |
| :--- | :--- | :--- |
| `GET /api/config` | 获取设备配置、运行状态与 RTC 信息 | - |
| `POST /api/set` | 修改亮度、模式、开关屏、时钟、夜间模式等 | `{"mode":0,"brightness":60}` |
| `POST /api/notify` | 推送临时滚动弹窗通知 | `{"text":"HELLO!","icon":4,"color":65484,"duration":6000}` |
| `POST /api/pomo` | 控制番茄钟（`start` / `toggle` / `reset` / `break`） | `{"act":"start","focus":25,"brk":5}` |
| `POST /api/pet` | 宠物互动（`feed` / `pat`） | `{"act":"feed"}` |
| `POST /api/game` | 切换或操控复古小游戏 | `{"index":0,"act":"reset"}` 或 `{"dir":"up"}` |
| `GET /api/frame` | 获取当前 8×32 画面（768B RGB）+ 10B 状态尾部 | - |
| `GET /update` | Wi-Fi 无线 OTA 固件升级页面 | - |

---

## 📁 目录结构

```text
pixelbox/
├── PixelBox/
│   ├── PixelBox.ino   # 主程序入口、Wi-Fi/mDNS/OTA、Web 服务器与主循环
│   ├── config.h       # 引脚定义、模式枚举与全局配置结构体
│   ├── gfx.h          # 8×32 WS2812B 显存、布局映射、字体与 10 组像素图标
│   ├── hardware.h     # DS1307/DS3231 RTC、DFPlayer Mini、按键消抖、LittleFS 原子存储
│   ├── modes.h        # 7 大模式与 3 款复古小游戏的渲染与逻辑实现
│   └── webui.h        # 内置 PROGMEM 单页全中文 WebUI 2.0
├── .gitignore
├── LICENSE
└── README.md
```

---

## 📄 开源协议

本项目基于 [MIT License](LICENSE) 开源，欢迎自由使用、修改与二次开发。
