#pragma once
#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "gfx.h"
#include "hardware.h"

// 预设 8x32 像素画模板
inline void loadCanvasPreset(uint8_t preset) {
  memset(gCanvas, 0, sizeof(gCanvas));
  auto setC = [](int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (x >= 0 && x < MATRIX_W && y >= 0 && y < MATRIX_H) {
      gCanvas[x][y][0] = r; gCanvas[x][y][1] = g; gCanvas[x][y][2] = b;
    }
  };
  auto stampIcon = [&](uint8_t iconId, int ox, int oy) {
    if (iconId == 0 || iconId > 10) return;
    uint8_t idx = iconId - 1;
    for (int y = 0; y < 8; y++) {
      for (int x = 0; x < 8; x++) {
        uint8_t p = pgm_read_byte(&ICONS8X8[idx][y][x]);
        if (!p || p > 9) continue;
        setC(ox + x, oy + y,
             pgm_read_byte(&ICON_PAL[p][0]),
             pgm_read_byte(&ICON_PAL[p][1]),
             pgm_read_byte(&ICON_PAL[p][2]));
      }
    }
  };

  switch (preset % 4) {
    case 0:
      stampIcon(6, 1, 0);
      stampIcon(1, 12, 0);
      stampIcon(2, 23, 0);
      break;
    case 1: {
      const uint8_t ghost[7][7] = {
        {0,0,1,1,1,0,0},{0,1,1,1,1,1,0},{1,2,3,1,2,3,1},{1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1},{1,1,1,1,1,1,1},{1,0,1,0,1,0,1}
      };
      const uint8_t cols[4][3] = {{255,30,50}, {255,140,210}, {0,230,255}, {255,165,0}};
      for (int g = 0; g < 4; g++) {
        int ox = 1 + g * 8;
        for (int y = 0; y < 7; y++) {
          for (int x = 0; x < 7; x++) {
            uint8_t v = ghost[y][x];
            if (v == 1) setC(ox + x, y + 1, cols[g][0], cols[g][1], cols[g][2]);
            else if (v == 2) setC(ox + x, y + 1, 255, 255, 255);
            else if (v == 3) setC(ox + x, y + 1, 20, 40, 255);
          }
        }
      }
      break;
    }
    case 2:
      for (int x = 0; x < 32; x++) {
        int h = 2 + ((x * 5 + 3) % 4);
        if (x > 10 && x < 21) h = 1;
        for (int y = 0; y < 8; y++) {
          if (y >= 8 - h) {
            setC(x, y, 60, 10, 120);
          } else {
            int dx = x - 15, dy = y - 4;
            if (dx * dx + dy * dy <= 12) {
              setC(x, y, 255, (uint8_t)(60 + y * 35), 20);
            } else {
              uint8_t r, g, b;
              MatrixGfx::hsvToRgb((uint8_t)(160 + y * 12), 220, (uint8_t)(40 + y * 15), r, g, b);
              setC(x, y, r, g, b);
            }
          }
        }
      }
      break;
    case 3:
      for (int x = 0; x < 32; x++) {
        if ((x * 7) % 5 == 0) setC(x, (x * 3) % 6, 180, 220, 255);
      }
      stampIcon(2, 4, 0);
      stampIcon(4, 15, 0);
      stampIcon(7, 23, 0);
      break;
  }
}

// ======================== 全局临时弹窗通知 ========================
inline void triggerNotify(const char* text, uint32_t color = 0x00FFCC, uint8_t icon = 4, uint32_t durationMs = 7000) {
  strlcpy(gNotify.text, text, sizeof(gNotify.text));
  gNotify.color = color;
  gNotify.icon = icon;
  gNotify.durationMs = constrain(durationMs, 2000UL, 30000UL);
  gNotify.startMs = millis();
  gNotify.active = true;
  gAudio.playTrack(8);
}

// ======================== 1. 炫彩像素时钟 ========================
static uint32_t gClockDatePreviewUntilMs = 0;

inline void previewClockDate(uint32_t ms = 4000) {
  gClockDatePreviewUntilMs = millis() + ms;
}

inline void renderClock(uint32_t now) {
  gGfx.clear();
  time_t t = time(nullptr);
  struct tm* ti = localtime(&t);

  uint8_t r = 255, g = 255, b = 255;
  bool rainbow = (gCfg.clockStyle == 0);
  if (gCfg.clockStyle == 1) { r = 0; g = 235; b = 255; }
  else if (gCfg.clockStyle == 2) { r = 255; g = 165; b = 30; }
  else if (gCfg.clockStyle == 3) { r = 240; g = 245; b = 255; }

  uint8_t hue = (now / 45) & 0xFF;

  if (t < 1700000000) {
    uint32_t sec = now / 1000;
    char buf[10];
    snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)((sec / 60) % 60), (unsigned long)(sec % 60));
    gGfx.drawIcon(10, 0, 0);
    gGfx.drawText3x5(10, 1, buf, 0, 220, 255);
    return;
  }

  bool forcePreview = (gClockDatePreviewUntilMs > 0 && now < gClockDatePreviewUntilMs);
  bool showDate = forcePreview || (gCfg.clockShowDate && ((ti->tm_sec % 18) >= 15));
  if (showDate) {
    char dbuf[10];
    snprintf(dbuf, sizeof(dbuf), "%02d-%02d", ti->tm_mon + 1, ti->tm_mday);
    if (gCfg.clockDateIcon > 0) {
      gGfx.drawIcon(gCfg.clockDateIcon, 0, 0);
      gGfx.drawText3x5(10, 1, dbuf, 255, 195, 65);
    } else {
      gGfx.drawText3x5(6, 1, dbuf, 255, 195, 65);
    }
    return;
  } else if (gCfg.clockShowSec) {
    char buf[10];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", ti->tm_hour, ti->tm_min, ti->tm_sec);
    int16_t cx = 2;
    for (uint8_t i = 0; buf[i]; i++) {
      uint8_t cr = r, cg = g, cb = b;
      if (rainbow) MatrixGfx::hsvToRgb(hue + i * 24, 240, 255, cr, cg, cb);
      cx += gGfx.drawChar3x5(cx, 1, buf[i], cr, cg, cb);
    }
  } else {
    char buf[8];
    bool blink = ((now / 500) & 1) == 0;
    snprintf(buf, sizeof(buf), "%02d%c%02d", ti->tm_hour, blink ? ':' : ' ', ti->tm_min);
    int16_t cx = 3;
    for (uint8_t i = 0; buf[i]; i++) {
      uint8_t cr = r, cg = g, cb = b;
      if (rainbow) MatrixGfx::hsvToRgb(hue + i * 32, 240, 255, cr, cg, cb);
      if (buf[i] == ':') {
        gGfx.setPixel(cx + 1, 2, cr, cg, cb);
        gGfx.setPixel(cx + 1, 4, cr, cg, cb);
        cx += 4;
      } else if (buf[i] == ' ') {
        cx += 4;
      } else {
        cx += gGfx.drawChar5x7(cx, 0, buf[i], cr, cg, cb);
      }
    }
  }

  // 底部极简 7 格星期条：前 5 格工作日柔灰蓝，后 2 格周末淡暖红，今天清透点亮
  int wday = (ti->tm_wday == 0) ? 6 : (ti->tm_wday - 1);
  for (int d = 0; d < 7; d++) {
    int sx = 2 + d * 4;
    bool isWknd = (d >= 5);
    uint8_t dr, dg, db;
    if (d == wday) {
      if (isWknd) { dr = 255; dg = 135; db = 155; }
      else if (rainbow) { MatrixGfx::hsvToRgb(hue + 140, 180, 245, dr, dg, db); }
      else { dr = 210; dg = 245; db = 255; }
    } else {
      if (isWknd) { dr = 68; dg = 32; db = 42; }
      else { dr = 36; dg = 46; db = 66; }
    }
    gGfx.setPixel(sx, 7, dr, dg, db);
    gGfx.setPixel(sx + 1, 7, dr, dg, db);
    gGfx.setPixel(sx + 2, 7, dr, dg, db);
  }
}

// ======================== 2. 赛博像素宠物 ========================
struct CyberPet {
  float x = 12.0f;
  int8_t dir = 1;
  uint8_t mood = 85;
  uint8_t energy = 85;
  uint8_t state = 0;        // 0=漫步, 1=打盹, 2=吃小鱼, 3=害羞开心
  uint32_t stateEndMs = 0;
  uint32_t lastTickMs = 0;
  bool fishActive = false;
  int8_t fishX = 24;
  float fishY = 0;
};

static CyberPet gPet;

inline void petFeed() {
  gPet.fishActive = true;
  gPet.fishX = (gPet.x < 16) ? 24 : 5;
  gPet.fishY = 0.0f;
  gPet.state = 2;
  gPet.stateEndMs = millis() + 4500;
  gPet.energy = (gPet.energy + 25 > 100) ? 100 : (gPet.energy + 25);
  gPet.mood = (gPet.mood + 15 > 100) ? 100 : (gPet.mood + 15);
  gAudio.playTrack(9);
}

inline void petPat() {
  gPet.state = 3;
  gPet.stateEndMs = millis() + 3500;
  gPet.mood = (gPet.mood + 20 > 100) ? 100 : (gPet.mood + 20);
  gAudio.playTrack(4);
}

inline void renderPet(uint32_t now) {
  gGfx.clear();
  for (int i = 0; i < 32; i++) gGfx.setPixel(i, 7, 12, 18, 35);
  if (((now / 600) & 1) == 0) gGfx.setPixel(3, 0, 50, 60, 90);
  if (((now / 900) & 1) == 0) gGfx.setPixel(27, 1, 60, 50, 90);

  if (now - gPet.lastTickMs >= 90) {
    gPet.lastTickMs = now;
    if (gPet.state != 0 && now > gPet.stateEndMs) {
      gPet.state = 0;
      gPet.fishActive = false;
    }
    if (gPet.state == 0) {
      gPet.x += gPet.dir * 0.35f;
      if (gPet.x <= 2.0f) { gPet.x = 2.0f; gPet.dir = 1; }
      if (gPet.x >= 21.0f) { gPet.x = 21.0f; gPet.dir = -1; }
      if (random(0, 180) == 0) {
        gPet.state = 1;
        gPet.stateEndMs = now + 5000;
      }
    } else if (gPet.state == 2 && gPet.fishActive) {
      if (gPet.fishY < 5.0f) gPet.fishY += 0.6f;
      float targetX = gPet.fishX - 3.0f;
      if (fabs(gPet.x - targetX) > 1.0f) {
        gPet.dir = (targetX > gPet.x) ? 1 : -1;
        gPet.x += gPet.dir * 0.75f;
      } else if (gPet.fishY >= 4.5f) {
        gPet.fishActive = false;
        gPet.state = 3;
        gPet.stateEndMs = now + 2600;
      }
    }
  }

  if (gPet.fishActive) {
    int fx = gPet.fishX, fy = (int)gPet.fishY;
    gGfx.setPixel(fx, fy, 0, 190, 255);
    gGfx.setPixel(fx + 1, fy, 0, 230, 255);
    gGfx.setPixel(fx + 2, fy, 255, 255, 255);
    gGfx.setPixel(fx - 1, fy - 1, 0, 150, 220);
    gGfx.setPixel(fx - 1, fy + 1, 0, 150, 220);
  }

  int px = (int)gPet.x;
  int hop = (gPet.state == 3 && ((now / 180) & 1)) ? -1 : 0;
  int py = 1 + hop;
  bool blinking = (now % 3400) < 160;
  bool legStep = ((now / 220) & 1) && (gPet.state == 0 || gPet.state == 2);

  uint8_t br = 225, bg = 230, bb = 245;
  gGfx.setPixel(px + 1, py, br, bg, bb);
  gGfx.setPixel(px + 5, py, br, bg, bb);
  gGfx.fillRect(px + 1, py + 1, 5, 4, br, bg, bb);
  int tailX = (gPet.dir > 0) ? (px) : (px + 6);
  int tailY = py + 3 + (((now / 260) & 1) ? -1 : 0);
  gGfx.setPixel(tailX, py + 4, 255, 130, 190);
  gGfx.setPixel(tailX + (gPet.dir > 0 ? -1 : 1), tailY, 255, 130, 190);

  if (gPet.state != 1) {
    gGfx.setPixel(px + (legStep ? 1 : 2), py + 5, 190, 200, 220);
    gGfx.setPixel(px + (legStep ? 5 : 4), py + 5, 190, 200, 220);
  }

  if (gPet.state == 1) {
    gGfx.setPixel(px + 2, py + 2, 70, 90, 140);
    gGfx.setPixel(px + 4, py + 2, 70, 90, 140);
    int zy = 3 - ((now / 350) % 4);
    gGfx.setPixel(px + 7, zy, 120, 200, 255);
    gGfx.setPixel(px + 8, zy, 120, 200, 255);
    gGfx.setPixel(px + 7, zy + 1, 80, 150, 220);
  } else if (gPet.state == 3) {
    gGfx.setPixel(px + 2, py + 2, 255, 60, 150);
    gGfx.setPixel(px + 4, py + 2, 255, 60, 150);
    gGfx.setPixel(px + 1, py + 3, 255, 90, 140);
    gGfx.setPixel(px + 5, py + 3, 255, 90, 140);
    int hy = 2 - ((now / 250) % 3);
    gGfx.setPixel(px + 7, hy, 255, 40, 90);
    gGfx.setPixel(px + 9, hy, 255, 40, 90);
    gGfx.setPixel(px + 8, hy + 1, 255, 40, 90);
  } else if (!blinking) {
    int eyeShift = (gPet.dir > 0) ? 1 : 0;
    gGfx.setPixel(px + 1 + eyeShift, py + 2, 0, 210, 255);
    gGfx.setPixel(px + 4 + eyeShift, py + 2, 0, 210, 255);
    gGfx.setPixel(px + 3, py + 3, 255, 110, 160);
  }
}

// ======================== 3. 桌搭炫酷动效 (5 种) ========================
struct FxState {
  int8_t rainY[32];
  uint8_t rainSpd[32];
  uint8_t heat[32][8];
  uint8_t eqVal[16];
  uint8_t eqPeak[16];
  int8_t metX[3] = {-5, -15, -25};
  uint8_t metY[3] = {1, 4, 6};
  uint8_t metHue[3] = {140, 210, 35};
  bool inited = false;
  uint32_t lastStepMs = 0;
};

static FxState gFx;

inline void renderFX(uint32_t now) {
  if (!gFx.inited) {
    for (int i = 0; i < 32; i++) {
      gFx.rainY[i] = random(-12, 8);
      gFx.rainSpd[i] = random(1, 3);
    }
    memset(gFx.heat, 0, sizeof(gFx.heat));
    memset(gFx.eqVal, 0, sizeof(gFx.eqVal));
    memset(gFx.eqPeak, 0, sizeof(gFx.eqPeak));
    gFx.inited = true;
  }

  switch (gCfg.fxIndex % 5) {
    case 0: // 黑客帝国代码雨
      if (now - gFx.lastStepMs >= 55) {
        gFx.lastStepMs = now;
        gGfx.fadeAll(175);
        for (int x = 0; x < 32; x++) {
          if ((now / 55) % gFx.rainSpd[x] == 0) {
            gFx.rainY[x]++;
            if (gFx.rainY[x] >= 0 && gFx.rainY[x] < 8) gGfx.setPixel(x, gFx.rainY[x], 190, 255, 200);
            if (gFx.rainY[x] - 1 >= 0 && gFx.rainY[x] - 1 < 8) gGfx.setPixel(x, gFx.rainY[x] - 1, 0, 230, 55);
            if (gFx.rainY[x] > 10 + random(0, 8)) {
              gFx.rainY[x] = -random(1, 10);
              gFx.rainSpd[x] = random(1, 3);
            }
          }
        }
      }
      break;
    case 1: // 赛博火焰
      if (now - gFx.lastStepMs >= 45) {
        gFx.lastStepMs = now;
        for (int x = 0; x < 32; x++) {
          for (int y = 0; y < 7; y++) {
            uint16_t avg = gFx.heat[x][y + 1]
                         + gFx.heat[(x + 31) & 31][y + 1]
                         + gFx.heat[(x + 1) & 31][y + 1];
            int nv = (int)(avg / 3) - random(14, 42);
            gFx.heat[x][y] = (nv > 0) ? (uint8_t)nv : 0;
          }
          gFx.heat[x][7] = (random(0, 100) < 68) ? (uint8_t)random(165, 255) : (uint8_t)random(50, 120);
          for (int y = 0; y < 8; y++) {
            uint8_t h = gFx.heat[x][y];
            uint8_t r = 0, g = 0, b = 0;
            if (h > 190) { r = 255; g = 255; b = (h - 190) * 4; }
            else if (h > 95) { r = 255; g = (h - 95) * 2; b = 0; }
            else { r = h * 2; }
            gGfx.setPixel(x, y, r, g, b);
          }
        }
      }
      break;
    case 2: { // 彩虹流体极光
      uint8_t t = (now / 28) & 0xFF;
      for (int x = 0; x < 32; x++) {
        for (int y = 0; y < 8; y++) {
          uint8_t h = (uint8_t)(x * 7 + y * 14 + t + (int)(20 * sinf((x + t * 0.2f) * 0.25f)));
          gGfx.setPixelHSV(x, y, h, 245, 230);
        }
      }
      break;
    }
    case 3: // 星空流星
      if (now - gFx.lastStepMs >= 45) {
        gFx.lastStepMs = now;
        gGfx.fadeAll(165);
        if (random(0, 100) < 45) {
          uint8_t v = random(70, 170);
          uint8_t vb = (v + 40 > 255) ? 255 : (v + 40);
          gGfx.setPixel(random(0, 32), random(0, 8), v, v, vb);
        }
        for (int m = 0; m < 3; m++) {
          gFx.metX[m]++;
          if (gFx.metX[m] >= 0 && gFx.metX[m] < 32) {
            gGfx.setPixelHSV(gFx.metX[m], gFx.metY[m], gFx.metHue[m], 140, 255);
          }
          if (gFx.metX[m] > 38) {
            gFx.metX[m] = -random(3, 18);
            gFx.metY[m] = random(0, 8);
            gFx.metHue[m] = random(0, 255);
          }
        }
      }
      break;
    case 4: // 16 段律动频谱条
      if (now - gFx.lastStepMs >= 55) {
        gFx.lastStepMs = now;
        gGfx.clear();
        for (int i = 0; i < 16; i++) {
          uint8_t target = (uint8_t)(2 + (int)(3.0f + 3.0f * sinf(now * 0.006f + i * 0.55f)) + random(0, 2));
          if (target > 8) target = 8;
          if (target >= gFx.eqVal[i]) gFx.eqVal[i] = target;
          else if (gFx.eqVal[i] > 0) gFx.eqVal[i]--;

          if (gFx.eqVal[i] >= gFx.eqPeak[i]) gFx.eqPeak[i] = gFx.eqVal[i];
          else if (gFx.eqPeak[i] > 0 && ((now / 110) & 1)) gFx.eqPeak[i]--;

          int bx = i * 2;
          for (int y = 0; y < gFx.eqVal[i]; y++) {
            uint8_t hue = (uint8_t)(i * 14 + (now / 40));
            gGfx.setPixelHSV(bx, 7 - y, hue, 250, 220);
            gGfx.setPixelHSV(bx + 1, 7 - y, hue, 250, 180);
          }
          if (gFx.eqPeak[i] > 0) {
            int py = 8 - gFx.eqPeak[i];
            gGfx.setPixel(bx, py, 255, 255, 255);
            gGfx.setPixel(bx + 1, py, 255, 255, 255);
          }
        }
      }
      break;
  }
}

// ======================== 4. 像素番茄钟 ========================
struct PomoState {
  bool running = false;
  bool isBreak = false;
  bool finished = false;
  uint32_t remainSec = 25 * 60;
  uint32_t totalSec = 25 * 60;
  uint32_t lastSecMs = 0;
};

static PomoState gPomo;

inline void pomoReset(bool toBreak = false) {
  gPomo.isBreak = toBreak;
  gPomo.totalSec = (uint32_t)(toBreak ? gCfg.pomoBreakMin : gCfg.pomoFocusMin) * 60;
  gPomo.remainSec = gPomo.totalSec;
  gPomo.running = false;
  gPomo.finished = false;
}

inline void pomoToggle() {
  if (gPomo.finished) {
    pomoReset(!gPomo.isBreak);
    gPomo.running = true;
    gPomo.lastSecMs = millis();
    return;
  }
  gPomo.running = !gPomo.running;
  gPomo.lastSecMs = millis();
  gAudio.playTrack(5);
}

inline void renderPomodoro(uint32_t now) {
  if (gPomo.running && !gPomo.finished && now - gPomo.lastSecMs >= 1000) {
    gPomo.lastSecMs += 1000;
    if (gPomo.remainSec > 0) gPomo.remainSec--;
    if (gPomo.remainSec == 0) {
      gPomo.running = false;
      gPomo.finished = true;
      gAudio.playTrack(gPomo.isBreak ? 7 : 6);
    }
  }

  gGfx.clear();
  if (gPomo.finished) {
    bool flash = ((now / 300) & 1) == 0;
    gGfx.drawIcon(7, 0, 0);
    gGfx.drawText3x5(10, 1, flash ? "DONE!" : "BREAK", flash ? 255 : 40, flash ? 220 : 255, 40);
    return;
  }

  gGfx.drawIcon(gPomo.isBreak ? 1 : 9, 0, 0);
  uint32_t mm = gPomo.remainSec / 60;
  uint32_t ss = gPomo.remainSec % 60;
  bool showColon = !gPomo.running || (((now / 500) & 1) == 0);
  char buf[8];
  snprintf(buf, sizeof(buf), "%02lu%c%02lu", (unsigned long)mm, showColon ? ':' : ' ', (unsigned long)ss);

  uint8_t r = gPomo.isBreak ? 40 : (gPomo.running ? 255 : 140);
  uint8_t g = gPomo.isBreak ? 240 : (gPomo.running ? 110 : 145);
  uint8_t b = gPomo.isBreak ? 180 : (gPomo.running ? 60 : 170);
  int16_t cx = 12;
  for (uint8_t i = 0; buf[i]; i++) {
    if (buf[i] == ' ') cx += 2;
    else cx += gGfx.drawChar3x5(cx, 1, buf[i], r, g, b);
  }

  int barW = (gPomo.totalSec > 0) ? (int)((uint64_t)gPomo.remainSec * 22 / gPomo.totalSec) : 0;
  for (int i = 0; i < 22; i++) {
    if (i < barW) gGfx.setPixel(10 + i, 7, gPomo.isBreak ? 0 : 255, gPomo.isBreak ? 220 : 80, 70);
    else gGfx.setPixel(10 + i, 7, 20, 20, 28);
  }
}

// ======================== 5. 自定义弹幕 ========================
static int16_t gMarqueeX = MATRIX_W;
static uint32_t gMarqueeLastMs = 0;

inline void resetMarquee() { gMarqueeX = MATRIX_W; }

inline void renderMarqueeText(uint32_t now, const char* text, uint8_t icon, uint32_t color, uint8_t speedMs) {
  gGfx.clear();
  int16_t clipX = (icon > 0) ? 9 : 0;
  int16_t textW = (int16_t)strlen(text) * 6;
  if (now - gMarqueeLastMs >= speedMs) {
    gMarqueeLastMs = now;
    gMarqueeX--;
    if (gMarqueeX < clipX - textW - 4) gMarqueeX = MATRIX_W;
  }
  bool rainbow = (color == 0);
  gGfx.drawText5x7Clipped(gMarqueeX, 1, text, color, rainbow, (now / 25) & 0xFF, clipX);
  if (icon > 0) {
    gGfx.fillRect(0, 0, 9, 8, 0, 0, 0);
    gGfx.drawIcon(icon, 0, 0);
  }
}

// ======================== 6. 手绘像素画板 ========================
inline void renderCanvas() { memcpy(gGfx.fb, gCanvas, sizeof(gCanvas)); }

// ======================== 7. 复古 8-bit 游戏机 (贪吃蛇 / 恐龙跑酷 / 打砖块) ========================
enum GameInput : uint8_t {
  GIN_LEFT = 0,
  GIN_RIGHT = 1,
  GIN_UP = 2,
  GIN_DOWN = 3,
  GIN_L_DIR = 4,
  GIN_R_DIR = 5,
  GIN_ACTION = 6
};

struct ArcadeGame {
  bool gameOver = false;
  uint16_t score = 0;
  uint32_t lastTickMs = 0;
  uint32_t overMs = 0;

  int8_t sx[120], sy[120];
  uint8_t sLen = 4;
  int8_t sDx = 1, sDy = 0;
  int8_t nextDx = 1, nextDy = 0;
  int8_t foodX = 20, foodY = 4;

  float dinoY = 4.0f;
  float dinoVy = 0.0f;
  int8_t obsX[3] = {24, 38, 52};
  uint8_t obsType[3] = {0, 1, 0};

  int8_t padY = 2;
  float bx = 6.0f, by = 3.5f, bvx = 0.55f, bvy = 0.35f;
  uint8_t bricks[4][8];
};

static ArcadeGame gGame;

inline void gameReset() {
  gGame.gameOver = false;
  gGame.score = 0;
  gGame.lastTickMs = millis();

  gGame.sLen = 4;
  for (int i = 0; i < 4; i++) { gGame.sx[i] = 10 - i; gGame.sy[i] = 4; }
  gGame.sDx = 1; gGame.sDy = 0; gGame.nextDx = 1; gGame.nextDy = 0;
  gGame.foodX = random(14, 30); gGame.foodY = random(0, 8);

  gGame.dinoY = 4.0f; gGame.dinoVy = 0.0f;
  gGame.obsX[0] = 28; gGame.obsType[0] = 0;
  gGame.obsX[1] = 43; gGame.obsType[1] = 1;
  gGame.obsX[2] = 58; gGame.obsType[2] = 2;

  gGame.padY = 2;
  gGame.bx = 5.0f; gGame.by = 3.5f;
  gGame.bvx = 0.52f; gGame.bvy = 0.28f;
  for (int c = 0; c < 4; c++)
    for (int r = 0; r < 8; r++)
      gGame.bricks[c][r] = 1;
}

inline void gameInput(GameInput inp) {
  if (gGame.gameOver) {
    if (millis() - gGame.overMs > 500) {
      gameReset();
      gAudio.playTrack(3);
    }
    return;
  }

  uint8_t g = gCfg.gameIndex % 3;
  if (g == 0) {
    if (inp == GIN_LEFT) {
      int8_t ndx = gGame.sDy, ndy = -gGame.sDx;
      gGame.nextDx = ndx; gGame.nextDy = ndy;
    } else if (inp == GIN_RIGHT) {
      int8_t ndx = -gGame.sDy, ndy = gGame.sDx;
      gGame.nextDx = ndx; gGame.nextDy = ndy;
    } else if (inp == GIN_UP && gGame.sDy != 1) { gGame.nextDx = 0; gGame.nextDy = -1; }
    else if (inp == GIN_DOWN && gGame.sDy != -1) { gGame.nextDx = 0; gGame.nextDy = 1; }
    else if (inp == GIN_L_DIR && gGame.sDx != 1) { gGame.nextDx = -1; gGame.nextDy = 0; }
    else if (inp == GIN_R_DIR && gGame.sDx != -1) { gGame.nextDx = 1; gGame.nextDy = 0; }
  } else if (g == 1) {
    if (gGame.dinoY >= 3.9f) {
      gGame.dinoVy = -1.12f;
      gAudio.playTrack(5);
    }
  } else if (g == 2) {
    if (inp == GIN_LEFT || inp == GIN_UP) {
      if (gGame.padY > 0) gGame.padY--;
    } else if (inp == GIN_RIGHT || inp == GIN_DOWN) {
      if (gGame.padY < 5) gGame.padY++;
    }
  }
}

inline void renderGame(uint32_t now) {
  gGfx.clear();
  if (gGame.gameOver) {
    char buf[12];
    snprintf(buf, sizeof(buf), "SC:%u", gGame.score);
    gGfx.drawIcon(7, 0, 0);
    gGfx.drawText3x5(10, 1, buf, 255, 200, 40);
    if (((now / 400) & 1) == 0) gGfx.setPixel(31, 7, 255, 60, 60);
    return;
  }

  uint8_t g = gCfg.gameIndex % 3;
  if (g == 0) { // 贪吃蛇
    uint16_t stepMs = (gGame.score < 20) ? (185 - gGame.score * 4) : 105;
    if (now - gGame.lastTickMs >= stepMs) {
      gGame.lastTickMs = now;
      gGame.sDx = gGame.nextDx; gGame.sDy = gGame.nextDy;
      int8_t nx = gGame.sx[0] + gGame.sDx;
      int8_t ny = gGame.sy[0] + gGame.sDy;
      if (nx < 0) nx = MATRIX_W - 1; else if (nx >= MATRIX_W) nx = 0;
      if (ny < 0) ny = MATRIX_H - 1; else if (ny >= MATRIX_H) ny = 0;

      bool hit = false;
      for (int i = 0; i < gGame.sLen - 1; i++) {
        if (gGame.sx[i] == nx && gGame.sy[i] == ny) { hit = true; break; }
      }
      if (hit) {
        gGame.gameOver = true;
        gGame.overMs = now;
        gAudio.playTrack(10);
        return;
      }

      bool ate = (nx == gGame.foodX && ny == gGame.foodY);
      if (ate && gGame.sLen < 115) gGame.sLen++;
      for (int i = gGame.sLen - 1; i > 0; i--) {
        gGame.sx[i] = gGame.sx[i - 1];
        gGame.sy[i] = gGame.sy[i - 1];
      }
      gGame.sx[0] = nx; gGame.sy[0] = ny;

      if (ate) {
        gGame.score++;
        gAudio.playTrack(4);
        for (int tries = 0; tries < 40; tries++) {
          int8_t fx = random(0, MATRIX_W), fy = random(0, MATRIX_H);
          bool onSnake = false;
          for (int i = 0; i < gGame.sLen; i++)
            if (gGame.sx[i] == fx && gGame.sy[i] == fy) onSnake = true;
          if (!onSnake) { gGame.foodX = fx; gGame.foodY = fy; break; }
        }
      }
    }
    uint8_t pulse = 170 + (uint8_t)(85 * sinf(now * 0.01f));
    gGfx.setPixel(gGame.foodX, gGame.foodY, pulse, 25, 40);
    for (int i = gGame.sLen - 1; i >= 0; i--) {
      if (i == 0) gGfx.setPixel(gGame.sx[0], gGame.sy[0], 255, 255, 255);
      else gGfx.setPixelHSV(gGame.sx[i], gGame.sy[i], (uint8_t)(85 + i * 7), 240, 220);
    }
  } else if (g == 1) { // 恐龙跑酷
    uint16_t stepMs = (gGame.score < 80) ? (75 - gGame.score / 3) : 48;
    if (now - gGame.lastTickMs >= stepMs) {
      gGame.lastTickMs = now;
      gGame.dinoY += gGame.dinoVy;
      gGame.dinoVy += 0.22f;
      if (gGame.dinoY >= 4.0f) { gGame.dinoY = 4.0f; gGame.dinoVy = 0.0f; }

      for (int i = 0; i < 3; i++) {
        gGame.obsX[i]--;
        if (gGame.obsX[i] < -2) {
          int8_t maxX = 32;
          for (int j = 0; j < 3; j++) if (gGame.obsX[j] > maxX) maxX = gGame.obsX[j];
          gGame.obsX[i] = maxX + random(13, 21);
          gGame.obsType[i] = random(0, (gGame.score > 15) ? 3 : 2);
          gGame.score++;
        }
        int dy = (int)roundf(gGame.dinoY);
        int ox = gGame.obsX[i];
        if (ox >= 3 && ox <= 5) {
          if (gGame.obsType[i] == 0 && dy + 2 >= 5) { gGame.gameOver = true; gGame.overMs = now; gAudio.playTrack(10); }
          if (gGame.obsType[i] == 1 && dy + 2 >= 4) { gGame.gameOver = true; gGame.overMs = now; gAudio.playTrack(10); }
          if (gGame.obsType[i] == 2 && dy <= 3 && dy + 2 >= 2) { gGame.gameOver = true; gGame.overMs = now; gAudio.playTrack(10); }
        }
      }
    }
    for (int x = 0; x < 32; x++) gGfx.setPixel(x, 7, 30, 50, 35);
    int dy = (int)roundf(gGame.dinoY);
    gGfx.setPixel(4, dy, 40, 240, 120);
    gGfx.setPixel(5, dy, 255, 255, 255);
    gGfx.setPixel(4, dy + 1, 40, 240, 120);
    gGfx.setPixel(5, dy + 1, 40, 240, 120);
    gGfx.setPixel(3, dy + 1, 30, 190, 90);
    bool runLeg = ((now / 120) & 1);
    gGfx.setPixel(runLeg ? 4 : 5, dy + 2, 40, 240, 120);
    for (int i = 0; i < 3; i++) {
      int ox = gGame.obsX[i];
      if (ox < 0 || ox >= 32) continue;
      if (gGame.obsType[i] == 0) {
        gGfx.setPixel(ox, 6, 255, 70, 50);
        gGfx.setPixel(ox, 5, 255, 110, 50);
      } else if (gGame.obsType[i] == 1) {
        gGfx.setPixel(ox, 6, 255, 50, 40);
        gGfx.setPixel(ox, 5, 255, 90, 40);
        gGfx.setPixel(ox, 4, 255, 160, 40);
      } else {
        int wing = ((now / 150) & 1) ? -1 : 1;
        gGfx.setPixel(ox, 2, 200, 60, 255);
        gGfx.setPixel(ox + 1, 2 + wing, 255, 100, 255);
      }
    }
  } else { // 横版像素打砖块
    if (now - gGame.lastTickMs >= 42) {
      gGame.lastTickMs = now;
      if (gBtns.isPressed(0) && gGame.padY > 0) gGame.padY--;
      if (gBtns.isPressed(2) && gGame.padY < 5) gGame.padY++;

      gGame.bx += gGame.bvx;
      gGame.by += gGame.bvy;

      if (gGame.by <= 0.0f) { gGame.by = 0.0f; gGame.bvy = fabs(gGame.bvy); }
      if (gGame.by >= 7.0f) { gGame.by = 7.0f; gGame.bvy = -fabs(gGame.bvy); }
      if (gGame.bx >= 31.0f) { gGame.bx = 31.0f; gGame.bvx = -fabs(gGame.bvx); }

      if (gGame.bx <= 2.0f && gGame.bvx < 0) {
        int iy = (int)roundf(gGame.by);
        if (iy >= gGame.padY - 1 && iy <= gGame.padY + 3) {
          gGame.bx = 2.0f;
          gGame.bvx = fabs(gGame.bvx);
          float rel = gGame.by - (gGame.padY + 1.0f);
          gGame.bvy = constrain(rel * 0.32f, -0.55f, 0.55f);
          if (fabs(gGame.bvy) < 0.12f) gGame.bvy = (rel >= 0) ? 0.18f : -0.18f;
          gAudio.playTrack(5);
        }
      }
      if (gGame.bx < 0.0f) {
        gGame.gameOver = true;
        gGame.overMs = now;
        gAudio.playTrack(10);
        return;
      }

      int ix = (int)roundf(gGame.bx);
      int iy = (int)roundf(gGame.by);
      if (ix >= 25 && ix <= 28 && iy >= 0 && iy < 8) {
        int c = ix - 25;
        if (gGame.bricks[c][iy]) {
          gGame.bricks[c][iy] = 0;
          gGame.bvx = -gGame.bvx;
          gGame.score++;
          gAudio.playTrack(4);
        }
      }

      bool anyLeft = false;
      for (int c = 0; c < 4; c++)
        for (int r = 0; r < 8; r++)
          if (gGame.bricks[c][r]) anyLeft = true;
      if (!anyLeft) {
        for (int c = 0; c < 4; c++)
          for (int r = 0; r < 8; r++)
            gGame.bricks[c][r] = 1;
        gGame.bvx = (gGame.bvx > 0) ? 0.62f : -0.62f;
      }
    }

    for (int dy = 0; dy < 3; dy++) gGfx.setPixel(1, gGame.padY + dy, 0, 235, 255);
    const uint8_t colHue[4] = {0, 38, 100, 175};
    for (int c = 0; c < 4; c++)
      for (int r = 0; r < 8; r++)
        if (gGame.bricks[c][r]) gGfx.setPixelHSV(25 + c, r, colHue[c], 245, 220);
    gGfx.setPixel((int)roundf(gGame.bx), (int)roundf(gGame.by), 255, 255, 255);
  }
}

// ======================== 模式 7: 实时天气卡片（高颜值 4x6 渐变大字 + 昼夜动态像素图标） ========================
struct Glyph4x6 {
  char c;
  uint8_t w;
  uint8_t col[4]; // 每列低 6 位代表行 0..5
};

static const Glyph4x6 FONT4X6_W[] PROGMEM = {
  {'0', 4, {0x1E, 0x21, 0x21, 0x1E}},
  {'1', 3, {0x22, 0x3F, 0x20, 0x00}},
  {'2', 4, {0x32, 0x29, 0x25, 0x22}},
  {'3', 4, {0x12, 0x21, 0x25, 0x1A}},
  {'4', 4, {0x0C, 0x0A, 0x3F, 0x08}},
  {'5', 4, {0x17, 0x25, 0x25, 0x19}},
  {'6', 4, {0x1E, 0x25, 0x25, 0x18}},
  {'7', 4, {0x01, 0x39, 0x05, 0x03}},
  {'8', 4, {0x1A, 0x25, 0x25, 0x1A}},
  {'9', 4, {0x06, 0x29, 0x29, 0x1E}},
  {'-', 3, {0x08, 0x08, 0x08, 0x00}},
  {'C', 4, {0x1E, 0x21, 0x21, 0x12}},
  {'o', 3, {0x02, 0x05, 0x02, 0x00}}, // 空心 3x3 温度符号 °
  {'%', 4, {0x21, 0x18, 0x06, 0x21}}
};

inline int16_t drawChar4x6Grad(int16_t x, int16_t y, char ch,
                               uint8_t r1, uint8_t g1, uint8_t b1,
                               uint8_t r2, uint8_t g2, uint8_t b2) {
  const size_t cnt = sizeof(FONT4X6_W) / sizeof(FONT4X6_W[0]);
  for (size_t i = 0; i < cnt; i++) {
    if ((char)pgm_read_byte(&FONT4X6_W[i].c) == ch) {
      uint8_t w = pgm_read_byte(&FONT4X6_W[i].w);
      for (uint8_t col = 0; col < w; col++) {
        uint8_t bits = pgm_read_byte(&FONT4X6_W[i].col[col]);
        for (uint8_t row = 0; row < 6; row++) {
          if (bits & (1 << row)) {
            uint8_t r = r1 + ((int)(r2 - r1) * row) / 5;
            uint8_t g = g1 + ((int)(g2 - g1) * row) / 5;
            uint8_t b = b1 + ((int)(b2 - b1) * row) / 5;
            gGfx.setPixel(x + col, y + row, r, g, b);
          }
        }
      }
      return w + 1;
    }
  }
  return 4;
}

inline int16_t measureText4x6(const char* s) {
  const size_t cnt = sizeof(FONT4X6_W) / sizeof(FONT4X6_W[0]);
  int16_t total = 0;
  while (*s) {
    uint8_t w = 3;
    for (size_t i = 0; i < cnt; i++) {
      if ((char)pgm_read_byte(&FONT4X6_W[i].c) == *s) {
        w = pgm_read_byte(&FONT4X6_W[i].w);
        break;
      }
    }
    total += w + 1;
    s++;
  }
  return (total > 0) ? (total - 1) : 0;
}

inline void drawWeatherIcon(uint32_t now, uint8_t code, bool isDay) {
  float breath = 0.5f + 0.5f * sinf(now * 0.0032f);
  uint8_t step = (now / 320) & 0x03;
  bool isRain = (code >= 51 && code <= 67) || (code >= 80 && code <= 82);
  bool isSnow = (code >= 71 && code <= 77) || (code >= 85 && code <= 86);
  bool isStorm = (code >= 95);
  bool isFog = (code == 45 || code == 48);

  if (code == 0) {
    if (isDay) {
      // ☀️ 白天晴：柔光圆太阳 + 呼吸金色光芒
      gGfx.fillRect(2, 2, 4, 4, 255, 180, 15);
      gGfx.fillRect(3, 3, 2, 2, 255, 245, 165);
      uint8_t rayV = (uint8_t)(110 + breath * 145);
      uint8_t rayG = (uint8_t)(65 + breath * 115);
      uint8_t diagV = (uint8_t)(255 - breath * 135);
      uint8_t diagG = (uint8_t)(165 - breath * 95);
      gGfx.setPixel(3, 0, rayV, rayG, 0); gGfx.setPixel(4, 0, rayV, rayG, 0);
      gGfx.setPixel(3, 7, rayV, rayG, 0); gGfx.setPixel(4, 7, rayV, rayG, 0);
      gGfx.setPixel(0, 3, rayV, rayG, 0); gGfx.setPixel(0, 4, rayV, rayG, 0);
      gGfx.setPixel(7, 3, rayV, rayG, 0); gGfx.setPixel(7, 4, rayV, rayG, 0);
      gGfx.setPixel(1, 1, diagV, diagG, 0); gGfx.setPixel(6, 1, diagV, diagG, 0);
      gGfx.setPixel(1, 6, diagV, diagG, 0); gGfx.setPixel(6, 6, diagV, diagG, 0);
    } else {
      // 🌙 夜晚晴：香槟金弯月 + 呼吸星光
      static const uint8_t moon[8][8] PROGMEM = {
        {0,0,0,0,0,0,0,0},
        {0,0,1,1,0,0,0,0},
        {0,1,2,0,0,0,0,0},
        {0,1,2,0,0,0,0,0},
        {0,1,2,0,0,0,0,0},
        {0,1,2,1,0,0,0,0},
        {0,0,1,1,1,0,0,0},
        {0,0,0,0,0,0,0,0}
      };
      for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
          uint8_t p = pgm_read_byte(&moon[y][x]);
          if (p == 1) gGfx.setPixel(x, y, 255, 210, 85);
          else if (p == 2) gGfx.setPixel(x, y, 255, 245, 175);
        }
      }
      uint8_t s1 = (uint8_t)(70 + breath * 185);
      uint8_t s2 = (uint8_t)(240 - breath * 170);
      gGfx.setPixel(6, 1, s1, s1, 255);
      gGfx.setPixel(5, 3, s2, (uint8_t)(s2 * 0.9f), 255);
      gGfx.setPixel(7, 5, (uint8_t)(s1 * 0.7f), (uint8_t)(s1 * 0.85f), 255);
    }
  } else if (code == 1 || code == 2) {
    // ⛅ 多云（区分昼夜太阳/月亮 + 柔光立体白云）
    if (isDay) {
      gGfx.fillRect(1, 0, 3, 3, 255, 195, 25);
      gGfx.setPixel(2, 1, 255, 245, 150);
    } else {
      gGfx.setPixel(2, 0, 255, 225, 110);
      gGfx.setPixel(1, 1, 255, 225, 110);
      gGfx.setPixel(2, 2, 255, 225, 110);
      gGfx.setPixel(6, 0, 120, 170, 255);
    }
    int ox = (step == 1 || step == 2) ? 1 : 0;
    gGfx.fillRect(2 + ox, 3, 3, 1, 235, 245, 255);
    gGfx.fillRect(1 + ox, 4, 6, 1, 195, 225, 255);
    gGfx.fillRect(1 + ox, 5, 6, 1, 130, 175, 225);
    gGfx.fillRect(2 + ox, 6, 4, 1, 90, 135, 190);
  } else if (code == 3) {
    // ☁️ 阴天：三层立体柔云轻摆
    int ox = (step == 1 || step == 2) ? 1 : 0;
    gGfx.fillRect(2 + ox, 2, 3, 1, 210, 225, 245);
    gGfx.fillRect(1 + ox, 3, 6, 1, 160, 185, 215);
    gGfx.fillRect(0 + ox, 4, 7, 1, 115, 145, 180);
    gGfx.fillRect(1 + ox, 5, 5, 1, 80, 108, 145);
  } else if (isFog) {
    // 🌫️ 雾：渐变呼吸雾带
    int ox = (step & 1);
    uint8_t m1 = (uint8_t)(120 + breath * 80);
    uint8_t m2 = (uint8_t)(195 - breath * 65);
    gGfx.fillRect(0 + ox, 1, 6, 1, m1, (uint8_t)(m1 + 15), (uint8_t)(m1 + 30));
    gGfx.fillRect(2 - ox, 3, 6, 1, m2, (uint8_t)(m2 + 12), (uint8_t)(m2 + 25));
    gGfx.fillRect(0 + ox, 5, 6, 1, m1, (uint8_t)(m1 + 10), (uint8_t)(m1 + 25));
    gGfx.fillRect(1 + ox, 7, 5, 1, 85, 110, 135);
  } else if (isRain) {
    // 🌧️ 下雨：立体蓝灰云 + 拖尾下落水蓝雨滴
    gGfx.fillRect(2, 0, 4, 1, 175, 200, 230);
    gGfx.fillRect(1, 1, 6, 1, 125, 155, 195);
    gGfx.fillRect(1, 2, 6, 1, 85, 115, 160);
    int r1 = 4 + (step % 4);
    int r2 = 4 + ((step + 2) % 4);
    int r3 = 4 + ((step + 1) % 4);
    gGfx.setPixel(1, r1, 45, 200, 255);
    if (r1 > 4) gGfx.setPixel(1, r1 - 1, 15, 75, 145);
    gGfx.setPixel(4, r2, 0, 225, 255);
    if (r2 > 4) gGfx.setPixel(4, r2 - 1, 15, 75, 145);
    gGfx.setPixel(6, r3, 65, 185, 255);
    if (r3 > 4) gGfx.setPixel(6, r3 - 1, 15, 75, 145);
  } else if (isSnow) {
    // ❄️ 下雪：霜白云 + 晶莹飘落雪花
    gGfx.fillRect(2, 0, 4, 1, 220, 238, 255);
    gGfx.fillRect(1, 1, 6, 2, 165, 205, 245);
    int s1 = 4 + (step % 4);
    int s2 = 4 + ((step + 2) % 4);
    gGfx.setPixel(1 + (step & 1), s1, 240, 252, 255);
    gGfx.setPixel(5 - (step & 1), s2, 140, 220, 255);
    gGfx.setPixel(3, 4 + ((step + 1) % 4), 255, 255, 255);
  } else if (isStorm) {
    // ⛈️ 雷暴：深紫云 + 锐利金色闪电
    gGfx.fillRect(2, 0, 4, 1, 125, 115, 165);
    gGfx.fillRect(1, 1, 6, 2, 85, 78, 130);
    bool flash = ((now / 180) % 9 == 0) || ((now / 180) % 9 == 2);
    if (flash) {
      gGfx.setPixel(4, 3, 255, 245, 95);
      gGfx.setPixel(3, 4, 255, 230, 35);
      gGfx.setPixel(4, 5, 255, 215, 25);
      gGfx.setPixel(3, 6, 255, 180, 10);
      gGfx.setPixel(2, 7, 255, 140, 0);
    } else {
      gGfx.setPixel(2, 4 + (step % 3), 55, 150, 255);
      gGfx.setPixel(6, 4 + ((step + 2) % 3), 55, 150, 255);
    }
  } else {
    gGfx.drawIcon(8, 0, 0);
  }
}

// 💧 湿度专属 8x8 动态立体水滴图标
inline void drawDropIcon(uint32_t now) {
  float breath = 0.5f + 0.5f * sinf(now * 0.004f);
  static const uint8_t drop[8][8] PROGMEM = {
    {0,0,0,1,0,0,0,0},
    {0,0,1,2,1,0,0,0},
    {0,1,3,2,2,1,0,0},
    {0,1,3,2,2,2,1,0},
    {1,2,3,2,2,2,1,0},
    {1,2,2,2,2,1,1,0},
    {0,1,1,1,1,1,0,0},
    {0,0,0,0,0,0,0,0}
  };
  uint8_t hi = (uint8_t)(180 + breath * 75);
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      uint8_t p = pgm_read_byte(&drop[y][x]);
      if (p == 1) gGfx.setPixel(x, y, 15, 135, 255);
      else if (p == 2) gGfx.setPixel(x, y, 45, 210, 255);
      else if (p == 3) gGfx.setPixel(x, y, hi, 248, 255);
    }
  }
}

inline void renderWeather(uint32_t now) {
  gGfx.clear();
  if (!gWeather.valid) {
    drawWeatherIcon(now, 1, true);
    uint8_t pulse = 130 + (uint8_t)(sinf(now * 0.005f) * 90.0f);
    gGfx.drawText3x5(11, 2, "SYNC", 0, pulse, 255);
    return;
  }

  bool showHum = (gWeather.showHumUntilMs > now) || (((now / 1000) % 11) >= 8);
  if (showHum) {
    drawDropIcon(now);
    char hbuf[8];
    snprintf(hbuf, sizeof(hbuf), "%d%%", (int)gWeather.humidity);
    int16_t tw = measureText4x6(hbuf);
    int16_t cx = 10 + (22 - tw) / 2;
    if (cx < 9) cx = 9;
    for (const char* p = hbuf; *p; p++) {
      cx += drawChar4x6Grad(cx, 1, *p, 185, 250, 255, 20, 155, 255);
    }
  } else {
    drawWeatherIcon(now, gWeather.wmoCode, gWeather.isDay);
    int tInt = (int)roundf(gWeather.temp);
    // 按冷暖温度区间动态匹配柔和上下渐变配色
    uint8_t r1, g1, b1, r2, g2, b2;
    if (tInt <= 0)       { r1 = 220; g1 = 248; b1 = 255; r2 = 45;  g2 = 175; b2 = 255; } // 冰川蓝白
    else if (tInt <= 14) { r1 = 155; g1 = 245; b1 = 255; r2 = 30;  g2 = 140; b2 = 255; } // 晴空青蓝
    else if (tInt <= 25) { r1 = 225; g1 = 255; b1 = 140; r2 = 30;  g2 = 225; b2 = 130; } // 舒适薄荷金
    else if (tInt <= 31) { r1 = 255; g1 = 235; b1 = 100; r2 = 255; g2 = 120; b2 = 25;  } // 暖阳琥珀橙
    else                 { r1 = 255; g1 = 195; b1 = 70;  r2 = 255; g2 = 45;  b2 = 55;  } // 炽热熔岩红

    char tbuf[10];
    snprintf(tbuf, sizeof(tbuf), "%doC", tInt); // 'o' 对应 3x3 空心 ° 符号
    int16_t tw = measureText4x6(tbuf);
    int16_t cx = 10 + (22 - tw) / 2;
    if (cx < 9) cx = 9;
    for (const char* p = tbuf; *p; p++) {
      if (*p == 'o') {
        cx += drawChar4x6Grad(cx, 1, 'o', 255, 240, 175, 255, 200, 95);
      } else {
        cx += drawChar4x6Grad(cx, 1, *p, r1, g1, b1, r2, g2, b2);
      }
    }
  }
}
