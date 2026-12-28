# ⚡ PixelBox —— 零基础也能玩的 ESP8266 极客像素盒

[![Build & Web Flasher](https://github.com/leavisung777-sys/pixelbox/actions/workflows/build-and-pages.yml/badge.svg)](https://github.com/leavisung777-sys/pixelbox/actions/workflows/build-and-pages.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-cyan.svg)](LICENSE)

把你手头的 **ESP8266 + 8×32 全彩像素屏**（比如闲置的 AWTRIX 2.0 像素时钟）刷上本固件，**插上电就能独立运行**：既是桌面炫彩时钟、实时动态天气、赛博电子猫、番茄钟、像素画板，也是一台内置贪吃蛇/恐龙跑酷/打砖块的复古小游戏机。

> ✅ **无需服务器、无需树莓派、无需一直开着电脑** —— 所有控制都在内置的**全中文网页**里点一点就能完成！  
> 🚀 **新手免装软件一键刷机（推荐）**：用电脑 Chrome / Edge 打开 👉 **[PixelBox 网页一键刷机中心](https://leavisung777-sys.github.io/pixelbox/)**，插上 USB 数据线即可直接刷入最新固件！

---

## 💡 灵感来源与致敬

本项目深受以下优秀开源项目与硬件设计的启发，在此特别致谢：

- **[AWTRIX](https://github.com/Blueforcer)**：启迪了本项目对 8×32 桌面像素盒的硬件兼容与多场景展示形态。由于经典的 AWTRIX 2.0 架构需要搭配一台常开的服务器（如电脑或树莓派）才能工作，很多只想当独立桌面摆件的玩家会觉得门槛偏高。
- **[PixelIt](https://github.com/pixelit-project/PixelIt)**：启迪了「**脱离独立服务器，直接把网页控制台装进 ESP8266 芯片里**」的轻量化思路。
- **硬件结构设计来源 · B站 UP 主「尹白猿agent」**：本项目所适配的 AWTRIX 2.0 扩展底板与整机内部结构设计来源于 UP 主 **尹白猿agent** 的开源项目 [AWTRIX2.0-Controller](https://github.com/yinbaiyuan/AWTRIX2.0-Controller)。

**PixelBox** 结合了上述灵感，从零为 **ESP8266** 重新设计了一套更贴合中文用户日常习惯的独立固件：开机即用、全中文界面、支持手机触屏手绘和玩小游戏、支持离线硬件时钟和夜间护眼模式，让老硬件重新焕发活力。

---

## ✨ 它能做什么？（内置 8 大模式）

| 模式 | 你可以用它来… |
| :--- | :--- |
| **⏰ 炫彩时钟** | 4 种配色（赛博彩虹/青色/琥珀金/纯白）、居中呼吸冒号、可选显示秒数；底部 7 格星期进度条（工作日/周末变色）；定时轮播日期，还能自己挑 ❤️/🐱/🚀/🔥/⚡ 等 9 种可爱小图标 |
| **🌤️ 实时天气** | 接入 **Open-Meteo 免费免 Key** 轻量天气接口，内置**全国「省 → 市 → 区/县」三级联动定位**与全球区县搜索；屏幕采用 **4×6 圆角渐变大字 + 真实空心 `°` 符号**，自动区分白天/夜晚动态切换 **☀️ 太阳 / 🌙 弯月星空**、飘云、落雨、飘雪、闪电，并轮换专属 **💧 水滴湿度页** |
| **🐱 赛博宠物** | 养一只在像素屏上眨眼、散步、犯困的赛博小猫；用手机网页或机身按键给它**喂小鱼干**、**摸摸头** |
| **✨ 炫酷动效** | 内置 5 种桌搭氛围灯光：黑客代码雨、赛博火焰、彩虹极光、星空流星、16 段律动频谱 |
| **🍅 像素番茄钟** | 一键切换 1 / 15 / 25 / 45 分钟或自定义专注与休息时长，屏幕顶部带进度条和倒计时提醒 |
| **💬 滚动弹幕** | 在屏幕上循环滚动你的专属英文标语（配图标 + 彩虹字）；也支持发送 6 秒临时弹窗通知 |
| **🎨 手绘画板** | 打开网页用手指或鼠标直接涂色，画完瞬间同步到真机屏幕！支持油漆桶填充、橡皮擦、15 步撤销、4 套预设模板，断电也能永久保存 |
| **👾 复古游戏** | 内置 **🐍 贪吃蛇 / 🦖 恐龙跑酷 / 🧱 打砖块**，支持手机触屏虚拟手柄、电脑键盘 `WASD`/方向键、以及机身实体按键直接开玩 |

### 🛡️ 为日常长期通电做的贴心细节
- **🔁 多模式自动轮播**：可自由勾选想要轮播的模式（如 时钟 → 天气 → 赛博小猫 → 动效）并设置停留秒数；番茄钟运行或玩游戏时自动暂停轮播，绝不打断你。
- **💾 配置与像素画一键备份/恢复**：网页一键导出 `.json` 备份文件（自动剔除 Wi-Fi 密码保护隐私），换板子或重刷固件时一键导入恢复所有设置与手绘画板。
- **📱 手机 PWA 桌面图标**：手机浏览器访问控制页面后点「添加到主屏幕」，即可生成 PixelBox 专属像素图标并以全屏模式打开。
- **🕐 离线也能准时走字**：如果你装了 DS1307 / DS3231 硬件时钟模块，开机自动识别，彻底断网也能精准显示时间；连上网后自动校时写回，支持网页切换全球时区。
- **🌙 夜间自动护眼**：可设置如 `23:00 → 07:30` 自动降为微光或自动息屏，早上自动亮回来；半夜想看时间按一下按键就能临时唤醒。
- **🛡️ 不怕直接拔电源**：采用「3 秒防抖 + 双备份原子写入」机制保存配置，降低突然断电导致配置丢失的概率，同时延长芯片闪存寿命。
- **🚀 以后升级免插线**：第一次用 USB 刷好后，以后升级固件直接打开网页无线升级（OTA），不用再拆线接电脑。

---

## 🔧 内部硬件结构与接线图

![PixelBox 内部硬件结构与接线示意图](docs/hardware-structure.png)

> **硬件设计来源说明**：上图展示的 AWTRIX 2.0 扩展底板与内部组装结构设计来源于 B 站 UP 主 **尹白猿agent** 的开源项目 [AWTRIX2.0-Controller](https://github.com/yinbaiyuan/AWTRIX2.0-Controller)。  
> **新手提示**：如果你没有同款扩展底板也没关系，最小只需要 **ESP8266 开发板 + 8×32 WS2812B 点阵屏 + 5V 电源** 用杜邦线照着上图的 `5V / D2 / GND` 接好就能点亮运行；三颗按键、RTC 离线时钟和语音模块都可以按需选装。

---

## 📦 动手前准备（新手检查清单）

在开始刷固件之前，确认你手头有以下物品：

1. **硬件本体**：ESP8266 开发板（常见为 **NodeMCU v2**，4MB 闪存） + **8×32 WS2812B 点阵屏**（常见 AWTRIX 2.0 成品木盒/亚克力盒开箱即兼容）。
2. **能传输数据的 USB 线**：⚠️ **最常见踩坑点！** 很多小电器送的线只能充电不能传数据，插上电脑没反应请立刻换一根确定能传文件的数据线。
3. **5V / 2A 电源头**：256 颗彩色灯珠功耗不小，日常使用建议插 5V 2A 及以上的充电头（不要插在供电不足的老旧 USB 口上）。
4. **2.4GHz Wi-Fi**：⚠️ ESP8266 芯片**只支持 2.4GHz Wi-Fi**，搜不到纯 5GHz 频段（家里是双频合一路由器一般可以直接连）。

---

## 🧭 零基础上手教程（推荐方式一：网页免环境一键刷机）

### ⚡ 方式一：浏览器一键刷机（最简单，3 分钟搞定！）
无需下载代码，无需安装 Arduino IDE，插上线点一下即可：

1. 用**能传数据的 USB 线**把像素盒插到电脑（若没识别出 COM 口，先装一下常见的 **CH340** 或 **CP2102** 串口驱动）。
2. 用电脑 **Chrome / Edge 浏览器** 打开 👉 **[PixelBox 网页一键刷机中心](https://leavisung777-sys.github.io/pixelbox/)**。
3. 点击 **「⚡ 连接像素盒并一键刷入固件」** → 选择你的 `COMx` 串口 → 点击 `Install` 等待约 40 秒即可自动刷完！
4. 刷完直接跳到下方 **「第 4 步：手机连热点配网」** 即可开始玩！

---

### 🛠️ 方式二：自己用 Arduino IDE 编译刷机（适合想改代码的玩家）

<details>
<summary>点击展开 Arduino IDE 完整图文步骤（3 步编译上传）</summary>

#### 第 1 步：下载本项目代码 & 安装软件
1. 点击本页面右上角绿色 **`<> Code`** 按钮 → 选择 **`Download ZIP`**，把压缩包下载到电脑并解压。
2. 下载并安装免费软件 **[Arduino IDE 2.x](https://www.arduino.cc/en/software)**。
3. 用数据线把像素盒插到电脑 USB 口。如果电脑「设备管理器 → 端口 (COM 和 LPT)」里没有出现新的 `COMx` 口，按你开发板上的小黑芯片型号安装对应串口驱动（常见只有两种：**CH340** 或 **CP2102**）。

#### 第 2 步：在 Arduino IDE 里装好 ESP8266 环境（只需一次）
1. 打开 Arduino IDE，点左上角 **文件 (File) → 首选项 (Preferences)**。
2. 在「附加开发板管理器网址」里粘贴下面这行地址，点确定：
   ```text
   https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. 点左侧边栏第 2 个图标 **开发板管理器 (Boards Manager)**，搜索 `esp8266`，安装 **`esp8266 by ESP8266 Community`**（推荐版本 `3.1.2`）。
4. 点左侧边栏第 3 个图标 **库管理器 (Library Manager)**，分别搜索并安装这两个库：
   - **`Adafruit NeoPixel`**（选最新版安装）
   - **`ArduinoJson`**（选 `7.x` 版本安装）

#### 第 3 步：选对参数，一键上传固件
1. 在 Arduino IDE 里点 **文件 → 打开**，找到刚才解压出来的 `PixelBox/PixelBox.ino` 打开它。
2. 点顶部菜单 **工具 (Tools)**，按下面核对 4 项设置（非常关键！）：
   - **开发板 (Board)**：`ESP8266 Boards` → **`NodeMCU 1.0 (ESP-12E Module)`**
   - **CPU Frequency**：**`160 MHz`**
   - **Flash Size**：**`4MB (FS:1MB OTA:~1019KB)`**
   - **端口 (Port)**：选择你的像素盒对应的 `COMx`（不确定是哪个？拔掉线看哪个消失了，插回去选它就行）
3. 点击左上角的向右箭头 **上传 (Upload →)**，耐心等待 1~2 分钟，下方提示 `Hard resetting via RTS pin...` 就大功告成了！

</details>

<details>
<summary>💻 进阶玩家：使用 Arduino CLI 命令行编译与烧录（点击展开）</summary>

```bash
# 1. 安装 ESP8266 核心与依赖库
arduino-cli core update-index --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core install esp8266:esp8266 --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli lib install "Adafruit NeoPixel" "ArduinoJson"

# 2. 编译固件
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2:xtal=160,eesz=4M1M ./PixelBox

# 3. 烧录到开发板（将 COM3 替换为实际串口，macOS/Linux 如 /dev/ttyUSB0）
arduino-cli upload -p COM3 --fqbn esp8266:esp8266:nodemcuv2:xtal=160,eesz=4M1M ./PixelBox
```

</details>

### 第 4 步：手机连热点配网，开始玩！
1. 刷完后像素盒会自动重启。如果是第一次联网，屏幕会滚动提示 `AP PIXELBOX 192.168.4.1`，同时放出一个无密码 Wi-Fi 热点：**`PixelBox-Setup`**。
2. 拿起手机（或电脑）连接 **`PixelBox-Setup`** 这个 Wi-Fi。
3. 浏览器通常会自动弹出控制页面；如果没弹出，手动打开浏览器输入 **`192.168.4.1`**。
4. 点顶部黄色提示条（或进入「⚙️ 硬件与系统」），点 **「🔍 扫描附近 2.4G Wi-Fi」** → 点选你家 Wi-Fi → 输入密码 → 点 **「保存并重连」**。
5. 等待几秒连上家里的 Wi-Fi 后，像素屏上会滚动播报它的局域网 IP（例如 `IP 192.168.x.x`）。手机切回你家 Wi-Fi，在浏览器输入 **`http://pixelbox.local`**（或者直接输入屏幕上滚出的 IP）就能打开控制面板畅玩全部功能！

---

## ❓ 新手常见问题排查（避坑指南）

- **Q1：刷完后屏幕显示花屏、字是反的、或者上下颠倒？**
  - 不同厂家点阵屏的灯珠走线顺序不一样，**完全正常！** 打开网页进入 **「⚙️ 硬件与系统 → 📐 屏幕方向校准」**，把 `布局 0` 到 `布局 7` 挨个点一遍，看到屏幕文字正常显示后点 **「保存配置」** 即可。
- **Q2：以后换了路由器，或者 Wi-Fi 密码输错了，连不上网页怎么办？**
  - 随时 **同时按住机身的 左键 + 右键 3 秒不放**，看到屏幕上出现 `AP...` 进度条读满后松手，设备就会重新放出 `PixelBox-Setup` 热点，按第 4 步重新配网即可。
- **Q3：为什么 `http://pixelbox.local` 偶尔打不开？**
  - 部分安卓手机或路由器不支持 mDNS 局域网域名解析。直接看像素盒刚通电时屏幕上滚动显示的 `IP xxx.xxx.xxx.xxx`，在浏览器地址栏输入这个数字 IP 就能秒开。
- **Q4：滚动弹幕为什么不能显示中文？**
  - 8×32 点阵高度只有 8 颗灯珠，塞不下清晰的汉字笔画，因此弹幕字库仅支持英文、数字和常用符号。如果想展示图案或自定义文字造型，可以切换到 **「🎨 手绘画板」** 自由绘制并保存。
- **Q5：机身按键没反应，或者左右按键反了？**
  - 不同底板的按键接线可能不同。打开网页进入 **「⚙️ 硬件与系统 → 🔘 实体按键检测与绑定」**，点击 **「开启实时电平检测」**，然后逐个按下机身按键，看屏幕上哪个 `GPIO` 数值发生变化，把对应的 GPIO 编号填进左/中/右键保存即可。
- **Q6：以后想更新固件，还要重新插 USB 线吗？**
  - 不需要！在网页进入 **「⚙️ 硬件与系统 → 🚀 打开 Wi-Fi 无线升级 (OTA)」**（或直接访问 `http://pixelbox.local/update`），选择编译导出的 `.bin` 固件文件上传即可无线更新。

---

## 🎮 实体三按键速查

| 按键动作 | 功能效果 |
| :--- | :--- |
| **息屏时按任意键** | 立刻亮屏唤醒 |
| **长按中键** | 切换到下一个模式 |
| **短按中键** | 番茄钟：暂停/继续；宠物：摸头；游戏：切换游戏/重开；其他模式：切换下一模式 |
| **短按左键 / 右键** | 时钟：换配色 / 开关秒数；天气：切湿度 / 立即刷新；宠物：喂鱼 / 摸头；动效：换特效；番茄钟：暂停 / 切休息；弹幕：调暗 / 调亮；画板：换预设模板；游戏：向左 / 向右操控 |
| **同时按住 左键 + 右键 3 秒** | 强制开启 `PixelBox-Setup` 配网热点（断网救砖） |

---

## 🔌 默认引脚映射（兼容常见 AWTRIX 2.0 底板）

如果你是自己用杜邦线 DIY 拼装的硬件，可以参考下面的默认接线（按键、RTC、音频引脚均可在网页中免改代码重新适配）：

| 模块 | 默认引脚 | 备注 |
| :--- | :--- | :--- |
| WS2812B 点阵数据 (`DIN`) | `D2` (`GPIO4`) | 如需修改可在 [config.h](PixelBox/config.h) 修改 `LED_PIN` |
| 左键 / 中键 / 右键 | `D0 (GPIO16)` / `D4 (GPIO2)` / `D8 (GPIO15)` | 默认高/低/高触发，支持网页实时探测改绑 |
| 硬件离线时钟 (`DS1307 / DS3231`) | 自动探测 | 开机自动扫描空闲 I2C 引脚（如 `SDA=D3/GPIO0`, `SCL=D1/GPIO5`） |
| DFPlayer Mini 语音模块（可选，默认关闭） | `RX=D7 (GPIO13)` / `TX=D5 (GPIO14)` | 网页「硬件与系统」中开启并可自定义引脚 |

---

<details>
<summary>📡 开发者扩展：内置 REST API 接口清单（点击展开）</summary>

所有控制能力均开放了轻量级 HTTP 接口，方便接入 Home Assistant、苹果快捷指令或个人脚本：

| 方法与路径 | 说明 | 请求体示例 |
| :--- | :--- | :--- |
| `GET /api/config` | 获取设备配置、运行状态与 RTC 信息 | - |
| `POST /api/set` | 修改亮度、模式、开关屏、时钟、夜间模式等 | `{"mode":0,"brightness":60}` |
| `POST /api/notify` | 推送临时滚动弹窗通知 | `{"text":"HELLO!","icon":4,"color":65484,"duration":6000}` |
| `POST /api/pomo` | 控制番茄钟（`start` / `toggle` / `reset` / `break`） | `{"act":"start","focus":25,"brk":5}` |
| `POST /api/pet` | 宠物互动（`feed` / `pat`） | `{"act":"feed"}` |
| `POST /api/game` | 切换或操控复古小游戏 | `{"index":0,"act":"reset"}` 或 `{"dir":"up"}` |
| `POST /api/weather/refresh` | 立即拉取最新实时天气 | `{}` |
| `GET /api/backup` | 导出配置与手绘画板 JSON 备份（不含 Wi-Fi 密码） | - |
| `POST /api/restore` | 导入 JSON 备份恢复全部设置与画板 | `{"config":{...},"canvas":"..."}` |
| `GET /manifest.webmanifest` | PWA 应用清单（用于手机添加到主屏幕） | - |
| `GET /api/frame` | 获取当前 8×32 画面（768B RGB）+ 10B 状态尾部 | - |
| `GET /update` | Wi-Fi 无线 OTA 固件升级页面 | - |

</details>

<details>
<summary>📁 项目源码结构（点击展开）</summary>

```text
pixelbox/
├── .github/workflows/
│   └── build-and-pages.yml     # GitHub Actions 自动编译、发布固件与部署网页刷机页
├── docs/
│   └── hardware-structure.png  # 内部硬件结构与接线示意图
├── webflasher/
│   └── index.html              # ESP Web Tools 免环境网页一键刷机页面
├── PixelBox/
│   ├── PixelBox.ino   # 主程序入口、Wi-Fi/mDNS/OTA、天气拉取、轮播引擎、Web 服务器
│   ├── config.h       # 引脚定义、8 大模式枚举与全局配置结构体
│   ├── gfx.h          # 8×32 WS2812B 显存、布局映射、字体与 10 组像素图标
│   ├── hardware.h     # DS1307/DS3231 RTC、DFPlayer Mini、按键消抖、LittleFS 原子存储
│   ├── modes.h        # 8 大模式（含动态天气图标）与 3 款复古小游戏的渲染与逻辑
│   └── webui.h        # 内置 PROGMEM 单页全中文 WebUI 2.1（含 PWA 与备份恢复）
├── .gitignore
├── LICENSE
└── README.md
```

</details>

---

## 📄 开源协议

本项目基于 [MIT License](LICENSE) 开源，欢迎自由使用、修改、二次开发或点个 Star ⭐ 支持！
