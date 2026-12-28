#pragma once
#include <Arduino.h>

// WS2812B 8x32 点阵数据引脚（默认 D2 / GPIO4，兼容常见 AWTRIX 2.0 / Maker Ape 底板）
static const uint8_t LED_PIN = 4;
static const uint8_t MATRIX_W = 32;
static const uint8_t MATRIX_H = 8;
static const uint16_t NUM_LEDS = MATRIX_W * MATRIX_H;

enum AppMode : uint8_t {
  MODE_CLOCK = 0,     // 炫彩像素时钟
  MODE_PET = 1,       // 赛博像素宠物
  MODE_FX = 2,        // 桌搭炫酷动效
  MODE_POMODORO = 3,  // 像素番茄钟
  MODE_MARQUEE = 4,   // 自定义滚动弹幕
  MODE_CANVAS = 5,    // 手绘像素画板
  MODE_GAME = 6,      // 复古 8-bit 游戏机
  MODE_WEATHER = 7,   // 实时天气卡片
  MODE_COUNT = 8
};

struct PixelBoxConfig {
  char wifiSsid[36] = "";
  char wifiPass[64] = "";

  // 0..7 覆盖常见 8x32 蛇形/逐行/旋转180°排列，支持网页一键校准
  uint8_t matrixLayout = 0;
  uint8_t brightness = 55;
  uint8_t mode = MODE_CLOCK;

  // 时钟设置
  uint8_t clockStyle = 0;       // 0=霓虹渐变, 1=青色未来, 2=复古琥珀, 3=纯净白
  bool clockShowSec = false;
  bool clockShowDate = true;
  uint8_t clockDateIcon = 1;    // 0=无, 1=爱心, 2=火箭, 3=音符, 4=闪电, 5=火焰, 6=小猫, 7=奖杯, 8=云朵, 9=番茄
  int8_t tzOffset = 8;

  // 动效 & 游戏索引
  uint8_t fxIndex = 0;          // 0=代码雨, 1=火焰, 2=彩虹极光, 3=星空流星, 4=频谱律动
  uint8_t gameIndex = 0;        // 0=贪吃蛇, 1=恐龙跑酷, 2=打砖块

  // 番茄钟
  uint8_t pomoFocusMin = 25;
  uint8_t pomoBreakMin = 5;

  // 弹幕
  char marqueeText[96] = "HELLO PIXELBOX!";
  uint8_t marqueeIcon = 1;      // 0=无, 1=爱心, 2=火箭, 3=音符, 4=闪电, 5=火焰, 6=小猫, 7=奖杯, 8=云朵
  uint8_t marqueeSpeed = 65;    // ms per pixel
  uint32_t marqueeColor = 0;    // 0 = 彩虹渐变，否则为 0xRRGGBB

  // 实体三按键（默认兼容常见 ESP8266 AWTRIX 底板，支持网页实时 GPIO 探测一键改绑）
  int8_t btnLeftPin = 16;       // D0 (GPIO16)
  bool btnLeftHigh = true;
  int8_t btnMidPin = 2;         // D4 (GPIO2)
  bool btnMidHigh = false;
  int8_t btnRightPin = 15;      // D8 (GPIO15)
  bool btnRightHigh = true;

  // DS1307 / DS3231 硬件离线时钟引脚 (-1 表示开机自动扫描 I2C 引脚)
  int8_t rtcSdaPin = -1;
  int8_t rtcSclPin = -1;

  // 夜间定时自动调暗 / 自动息屏
  bool nightEnabled = false;
  uint8_t nightStartH = 23;
  uint8_t nightStartM = 0;
  uint8_t nightEndH = 7;
  uint8_t nightEndM = 30;
  uint8_t nightAction = 0;      // 0=降为微光亮度, 1=自动息屏
  uint8_t nightBright = 8;      // 5..40

  // DFPlayer Mini (YX5200 / MH2024K-24SS) 可选语音音效模块（兼容 AWTRIX 2.0 底板：RX=D7/13, TX=D5/14）
  bool soundEnabled = false;
  uint8_t volume = 18;          // 0..30
  int8_t dfRxPin = 13;          // D7 (GPIO13)
  int8_t dfTxPin = 14;          // D5 (GPIO14)

  // 多模式自动轮播
  bool carouselEnabled = false;
  uint8_t carouselMask = 0x87;  // bit0..7 对应模式 0..7，默认勾选 时钟+宠物+动效+天气
  uint16_t carouselSec = 15;    // 每个模式停留秒数 (5..300)

  // 实时天气 (Open-Meteo 免 Key 轻量 HTTP 接口)
  bool weatherEnabled = true;
  char weatherCity[48] = "北京市·海淀区";
  float weatherLat = 39.9593f;
  float weatherLon = 116.2981f;
};

struct WeatherState {
  bool valid = false;
  float temp = 0.0f;
  int8_t humidity = 0;
  uint8_t wmoCode = 0;
  bool isDay = true;
  uint32_t lastFetchMs = 0;
  bool needFetch = true;
  uint32_t showHumUntilMs = 0;
};

struct NotifyState {
  bool active = false;
  char text[96] = "";
  uint8_t icon = 4;
  uint32_t color = 0x00FFCC;
  uint32_t startMs = 0;
  uint32_t durationMs = 6000;
};

extern PixelBoxConfig gCfg;
extern WeatherState gWeather;
extern NotifyState gNotify;
extern uint8_t gCanvas[MATRIX_W][MATRIX_H][3];
