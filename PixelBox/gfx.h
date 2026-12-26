#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "config.h"

// 轻量 3x5 迷你数字/大写字体（每字符 3 列，每列低 5 位为行 0..4）
struct Glyph3x5 {
  char c;
  uint8_t col[3];
};

static const Glyph3x5 FONT3X5[] PROGMEM = {
  {'0', {0x1F, 0x11, 0x1F}}, {'1', {0x02, 0x1F, 0x00}}, {'2', {0x1D, 0x15, 0x17}},
  {'3', {0x11, 0x15, 0x1F}}, {'4', {0x07, 0x04, 0x1F}}, {'5', {0x17, 0x15, 0x1D}},
  {'6', {0x1F, 0x15, 0x1D}}, {'7', {0x01, 0x01, 0x1F}}, {'8', {0x1F, 0x15, 0x1F}},
  {'9', {0x17, 0x15, 0x1F}}, {':', {0x0A, 0x00, 0x00}}, {'.', {0x10, 0x00, 0x00}},
  {'-', {0x04, 0x04, 0x04}}, {'+', {0x04, 0x0E, 0x04}}, {'/', {0x18, 0x04, 0x03}},
  {'%', {0x19, 0x04, 0x13}}, {'!', {0x17, 0x00, 0x00}}, {' ', {0x00, 0x00, 0x00}},
  {'A', {0x1E, 0x05, 0x1E}}, {'B', {0x1F, 0x15, 0x0A}}, {'C', {0x0E, 0x11, 0x11}},
  {'D', {0x1F, 0x11, 0x0E}}, {'E', {0x1F, 0x15, 0x11}}, {'F', {0x1F, 0x05, 0x01}},
  {'G', {0x0E, 0x11, 0x1D}}, {'H', {0x1F, 0x04, 0x1F}}, {'I', {0x11, 0x1F, 0x11}},
  {'J', {0x08, 0x10, 0x0F}}, {'K', {0x1F, 0x04, 0x1B}}, {'L', {0x1F, 0x10, 0x10}},
  {'M', {0x1F, 0x02, 0x1F}}, {'N', {0x1F, 0x06, 0x1F}}, {'O', {0x0E, 0x11, 0x0E}},
  {'P', {0x1F, 0x05, 0x02}}, {'Q', {0x0E, 0x19, 0x1E}}, {'R', {0x1F, 0x0D, 0x12}},
  {'S', {0x12, 0x15, 0x09}}, {'T', {0x01, 0x1F, 0x01}}, {'U', {0x1F, 0x10, 0x1F}},
  {'V', {0x0F, 0x10, 0x0F}}, {'W', {0x1F, 0x08, 0x1F}}, {'X', {0x1B, 0x04, 0x1B}},
  {'Y', {0x03, 0x1C, 0x03}}, {'Z', {0x19, 0x15, 0x13}}
};

// 标准 5x7 ASCII 字体 (32..95)
static const uint8_t FONT5X7[][5] PROGMEM = {
  {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
  {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
  {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00},
  {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
  {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00},
  {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
  {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10},
  {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
  {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00},
  {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
  {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3E},
  {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
  {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
  {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
  {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
  {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
  {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
  {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
  {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
  {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
  {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04},
  {0x40,0x40,0x40,0x40,0x40}
};

// 8x8 彩色像素图标调色板 (0=透明)
static const uint8_t ICON_PAL[10][3] PROGMEM = {
  {0,0,0},       {255,35,45},   {255,90,170}, {255,140,0},  {255,220,30},
  {35,235,90},   {0,220,255},   {40,110,255}, {180,60,255}, {255,255,255}
};

// 10 个内置 8x8 图标: 1=爱心, 2=火箭, 3=音符, 4=闪电, 5=火焰, 6=小猫, 7=奖杯, 8=云朵, 9=番茄, 10=WiFi
static const uint8_t ICONS8X8[10][8][8] PROGMEM = {
  { {0,0,0,0,0,0,0,0},{0,1,1,0,0,1,1,0},{1,2,1,1,1,1,1,1},{1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1},{0,1,1,1,1,1,1,0},{0,0,1,1,1,1,0,0},{0,0,0,1,1,0,0,0} },
  { {0,0,0,9,9,0,0,0},{0,0,9,6,6,9,0,0},{0,0,9,6,6,9,0,0},{0,9,9,9,9,9,9,0},
    {1,9,9,9,9,9,9,1},{1,0,9,9,9,9,0,1},{0,0,3,4,4,3,0,0},{0,0,0,1,3,0,0,0} },
  { {0,0,0,6,6,6,6,0},{0,0,0,6,0,0,6,0},{0,0,0,6,0,0,6,0},{0,0,0,6,0,0,6,0},
    {0,6,6,6,0,6,6,0},{6,8,6,6,6,8,6,0},{0,6,6,0,0,6,6,0},{0,0,0,0,0,0,0,0} },
  { {0,0,0,0,4,4,0,0},{0,0,0,4,4,0,0,0},{0,0,4,4,0,0,0,0},{0,4,4,4,4,4,4,0},
    {0,0,0,0,4,4,0,0},{0,0,0,4,4,0,0,0},{0,0,4,4,0,0,0,0},{0,0,4,0,0,0,0,0} },
  { {0,0,0,1,0,0,0,0},{0,0,1,3,0,1,0,0},{0,1,3,3,1,3,0,0},{0,1,3,4,3,3,1,0},
    {1,3,4,4,4,3,1,0},{1,3,4,9,4,3,1,0},{0,1,3,4,3,1,0,0},{0,0,1,1,1,0,0,0} },
  { {0,9,0,0,0,0,9,0},{0,9,2,0,0,2,9,0},{0,9,9,9,9,9,9,0},{9,9,6,9,9,6,9,9},
    {9,9,9,9,9,9,9,9},{0,9,9,2,2,9,9,0},{0,0,9,9,9,9,0,0},{0,0,0,0,0,0,0,0} },
  { {0,4,4,4,4,4,4,0},{3,4,9,4,4,4,4,3},{3,4,4,4,4,4,4,3},{0,3,4,4,4,4,3,0},
    {0,0,0,4,4,0,0,0},{0,0,0,4,4,0,0,0},{0,0,3,4,4,3,0,0},{0,3,3,3,3,3,3,0} },
  { {0,0,6,6,6,0,0,0},{0,6,6,6,6,6,0,0},{6,6,6,6,6,6,6,0},{6,6,6,6,6,6,6,6},
    {0,6,6,6,6,6,6,0},{0,0,0,0,0,0,0,0},{0,5,5,0,7,7,7,0},{0,0,0,0,0,0,0,0} },
  { {0,0,0,5,5,0,0,0},{0,0,5,5,5,5,0,0},{0,1,1,5,1,1,1,0},{1,1,2,1,1,1,1,1},
    {1,1,1,1,1,1,1,1},{1,1,1,1,1,1,1,1},{0,1,1,1,1,1,1,0},{0,0,1,1,1,1,0,0} },
  { {0,0,6,6,6,6,0,0},{0,6,0,0,0,0,6,0},{6,0,0,6,6,0,0,6},{0,0,6,0,0,6,0,0},
    {0,0,0,6,6,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,9,9,0,0,0},{0,0,0,9,9,0,0,0} }
};

class MatrixGfx {
public:
  Adafruit_NeoPixel strip;
  uint8_t fb[MATRIX_W][MATRIX_H][3];
  uint8_t prevFb[MATRIX_W][MATRIX_H][3];
  bool dirtyForce = true;

  MatrixGfx() : strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800) {}

  void begin() {
    strip.begin();
    strip.setBrightness((uint8_t)constrain((int)gCfg.brightness, 5, 180));
    clear();
    dirtyForce = true;
    show();
  }

  void setBrightness(uint8_t b) {
    gCfg.brightness = (uint8_t)constrain((int)b, 5, 180);
    strip.setBrightness(gCfg.brightness);
    dirtyForce = true;
  }

  void clear() { memset(fb, 0, sizeof(fb)); }

  void fadeAll(uint8_t scale256) {
    for (uint8_t x = 0; x < MATRIX_W; x++) {
      for (uint8_t y = 0; y < MATRIX_H; y++) {
        fb[x][y][0] = (uint16_t(fb[x][y][0]) * scale256) >> 8;
        fb[x][y][1] = (uint16_t(fb[x][y][1]) * scale256) >> 8;
        fb[x][y][2] = (uint16_t(fb[x][y][2]) * scale256) >> 8;
      }
    }
  }

  inline void setPixel(int16_t x, int16_t y, uint8_t r, uint8_t g, uint8_t b) {
    if (x < 0 || x >= MATRIX_W || y < 0 || y >= MATRIX_H) return;
    fb[x][y][0] = r; fb[x][y][1] = g; fb[x][y][2] = b;
  }

  static void hsvToRgb(uint8_t h, uint8_t s, uint8_t v, uint8_t &r, uint8_t &g, uint8_t &b) {
    if (s == 0) { r = g = b = v; return; }
    uint8_t region = h / 43;
    uint8_t rem = (h - (region * 43)) * 6;
    uint8_t p = (uint16_t(v) * (255 - s)) >> 8;
    uint8_t q = (uint16_t(v) * (255 - ((uint16_t(s) * rem) >> 8))) >> 8;
    uint8_t t = (uint16_t(v) * (255 - ((uint16_t(s) * (255 - rem)) >> 8))) >> 8;
    switch (region) {
      case 0: r = v; g = t; b = p; break;
      case 1: r = q; g = v; b = p; break;
      case 2: r = p; g = v; b = t; break;
      case 3: r = p; g = q; b = v; break;
      case 4: r = t; g = p; b = v; break;
      default: r = v; g = p; b = q; break;
    }
  }

  inline void setPixelHSV(int16_t x, int16_t y, uint8_t h, uint8_t s, uint8_t v) {
    uint8_t r, g, b;
    hsvToRgb(h, s, v, r, g, b);
    setPixel(x, y, r, g, b);
  }

  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t r, uint8_t g, uint8_t b) {
    for (int16_t dx = 0; dx < w; dx++)
      for (int16_t dy = 0; dy < h; dy++)
        setPixel(x + dx, y + dy, r, g, b);
  }

  // 支持 8 种物理点阵布线方式，适配任意 8x32 WS2812B 面板
  uint16_t mapXY(uint8_t x, uint8_t y) const {
    uint8_t layout = gCfg.matrixLayout & 0x07;
    uint8_t mx = x, my = y;
    if (layout & 4) {
      mx = (MATRIX_W - 1) - mx;
      my = (MATRIX_H - 1) - my;
    }
    switch (layout & 3) {
      case 0: return (mx & 1) ? (mx * MATRIX_H + (MATRIX_H - 1 - my)) : (mx * MATRIX_H + my);
      case 1: return (mx & 1) ? (mx * MATRIX_H + my) : (mx * MATRIX_H + (MATRIX_H - 1 - my));
      case 2: return mx * MATRIX_H + my;
      default: return (my & 1) ? (my * MATRIX_W + (MATRIX_W - 1 - mx)) : (my * MATRIX_W + mx);
    }
  }

  void show() {
    // 脏帧比对：画面未变化时不触发灯带刷新，避免无谓阻塞 Wi-Fi 中断
    if (!dirtyForce && memcmp(fb, prevFb, sizeof(fb)) == 0) return;
    memcpy(prevFb, fb, sizeof(fb));
    dirtyForce = false;
    for (uint8_t x = 0; x < MATRIX_W; x++) {
      for (uint8_t y = 0; y < MATRIX_H; y++) {
        uint16_t idx = mapXY(x, y);
        strip.setPixelColor(idx, fb[x][y][0], fb[x][y][1], fb[x][y][2]);
      }
    }
    strip.show();
  }

  void drawIcon(uint8_t iconId, int16_t ox, int16_t oy) {
    if (iconId == 0 || iconId > 10) return;
    uint8_t idx = iconId - 1;
    for (uint8_t y = 0; y < 8; y++) {
      for (uint8_t x = 0; x < 8; x++) {
        uint8_t p = pgm_read_byte(&ICONS8X8[idx][y][x]);
        if (p == 0 || p > 9) continue;
        setPixel(ox + x, oy + y,
                 pgm_read_byte(&ICON_PAL[p][0]),
                 pgm_read_byte(&ICON_PAL[p][1]),
                 pgm_read_byte(&ICON_PAL[p][2]));
      }
    }
  }

  int16_t drawChar3x5(int16_t x, int16_t y, char ch, uint8_t r, uint8_t g, uint8_t b) {
    if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
    const size_t count = sizeof(FONT3X5) / sizeof(FONT3X5[0]);
    for (size_t i = 0; i < count; i++) {
      char fc = (char)pgm_read_byte(&FONT3X5[i].c);
      if (fc == ch) {
        for (uint8_t col = 0; col < 3; col++) {
          uint8_t bits = pgm_read_byte(&FONT3X5[i].col[col]);
          for (uint8_t row = 0; row < 5; row++) {
            if (bits & (1 << row)) setPixel(x + col, y + row, r, g, b);
          }
        }
        return (ch == ':' || ch == '.' || ch == '!') ? 2 : 4;
      }
    }
    return 4;
  }

  void drawText3x5(int16_t x, int16_t y, const char* s, uint8_t r, uint8_t g, uint8_t b) {
    int16_t cx = x;
    while (*s) cx += drawChar3x5(cx, y, *s++, r, g, b);
  }

  int16_t drawChar5x7(int16_t x, int16_t y, char ch, uint8_t r, uint8_t g, uint8_t b, int16_t clipMinX = 0) {
    if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
    if (ch < 32 || ch > 95) ch = ' ';
    uint8_t idx = ch - 32;
    for (uint8_t col = 0; col < 5; col++) {
      uint8_t bits = pgm_read_byte(&FONT5X7[idx][col]);
      int16_t px = x + col;
      if (px < clipMinX || px >= MATRIX_W) continue;
      for (uint8_t row = 0; row < 7; row++) {
        if (bits & (1 << row)) setPixel(px, y + row, r, g, b);
      }
    }
    return 6;
  }

  void drawText5x7Clipped(int16_t x, int16_t y, const char* s, uint32_t rgb, bool rainbow, uint8_t hueBase, int16_t clipMinX = 0) {
    int16_t cx = x;
    uint8_t i = 0;
    while (*s) {
      uint8_t r, g, b;
      if (rainbow) hsvToRgb(hueBase + i * 18, 255, 255, r, g, b);
      else { r = (rgb >> 16) & 0xFF; g = (rgb >> 8) & 0xFF; b = rgb & 0xFF; }
      cx += drawChar5x7(cx, y, *s++, r, g, b, clipMinX);
      i++;
    }
  }
};

extern MatrixGfx gGfx;
