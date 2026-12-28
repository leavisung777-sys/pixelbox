#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <time.h>
#include <sys/time.h>
#include "config.h"

// ======================== DS1307 / DS3231 通用 I2C 离线时钟驱动 ========================
class DS3231Lite {
public:
  bool ready = false;
  int8_t sdaPin = -1;
  int8_t sclPin = -1;

  static uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
  static uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

  bool probeAt(int8_t sda, int8_t scl) {
    if (sda < 0 || scl < 0 || sda == scl) return false;
    if (sda == LED_PIN || scl == LED_PIN) return false;
    Wire.begin(sda, scl);
    Wire.setClock(100000);
    Wire.beginTransmission(0x68);
    if (Wire.endTransmission() != 0) return false;
    Wire.beginTransmission(0x69);
    if (Wire.endTransmission() == 0) return false;

    Wire.beginTransmission(0x68);
    Wire.write((uint8_t)0x00);
    if (Wire.endTransmission() != 0) return false;
    if (Wire.requestFrom((uint8_t)0x68, (uint8_t)7) != 7) return false;
    for (int i = 0; i < 7; i++) Wire.read();

    ready = true;
    sdaPin = sda;
    sclPin = scl;
    return true;
  }

  bool autoDetect() {
    ready = false;
    if (gCfg.rtcSdaPin >= 0 && gCfg.rtcSclPin >= 0) {
      if (probeAt(gCfg.rtcSdaPin, gCfg.rtcSclPin)) return true;
    }
    static const int8_t cands[] = {5, 0, 14, 12, 13}; // D1, D3, D5, D6, D7
    auto isBusy = [](int8_t p) -> bool {
      if (p == LED_PIN) return true;
      if (p == gCfg.btnLeftPin || p == gCfg.btnMidPin || p == gCfg.btnRightPin) return true;
      if (gCfg.soundEnabled && (p == gCfg.dfRxPin || p == gCfg.dfTxPin)) return true;
      return false;
    };
    for (size_t i = 0; i < 5; i++) {
      if (isBusy(cands[i])) continue;
      for (size_t j = 0; j < 5; j++) {
        if (i == j || isBusy(cands[j])) continue;
        if (probeAt(cands[i], cands[j])) {
          gCfg.rtcSdaPin = cands[i];
          gCfg.rtcSclPin = cands[j];
          return true;
        }
        yield();
      }
    }
    return false;
  }

  bool readTime(struct tm &out) {
    if (!ready) return false;
    Wire.begin(sdaPin, sclPin);
    Wire.beginTransmission(0x68);
    Wire.write((uint8_t)0x00);
    if (Wire.endTransmission() != 0) return false;
    if (Wire.requestFrom((uint8_t)0x68, (uint8_t)7) != 7) return false;
    uint8_t r[7];
    for (int i = 0; i < 7; i++) r[i] = Wire.read();
    if (r[0] & 0x80) return false;
    memset(&out, 0, sizeof(out));
    out.tm_sec  = bcd2dec(r[0] & 0x7F);
    out.tm_min  = bcd2dec(r[1] & 0x7F);
    out.tm_hour = bcd2dec(r[2] & 0x3F);
    out.tm_mday = bcd2dec(r[4] & 0x3F);
    out.tm_mon  = bcd2dec(r[5] & 0x1F) - 1;
    out.tm_year = bcd2dec(r[6]) + 100;
    if (out.tm_sec >= 60 || out.tm_min >= 60 || out.tm_hour >= 24 ||
        out.tm_mday < 1 || out.tm_mday > 31 || out.tm_mon < 0 || out.tm_mon > 11) {
      return false;
    }
    return true;
  }

  bool writeTime(const struct tm &in) {
    if (!ready) return false;
    int yr = in.tm_year - 100;
    if (yr < 20 || yr > 99) return false;
    Wire.begin(sdaPin, sclPin);
    Wire.beginTransmission(0x68);
    Wire.write((uint8_t)0x00);
    Wire.write((uint8_t)(dec2bcd((uint8_t)in.tm_sec) & 0x7F));
    Wire.write(dec2bcd((uint8_t)in.tm_min));
    Wire.write((uint8_t)(dec2bcd((uint8_t)in.tm_hour) & 0x3F));
    Wire.write(dec2bcd((uint8_t)(in.tm_wday + 1)));
    Wire.write(dec2bcd((uint8_t)in.tm_mday));
    Wire.write(dec2bcd((uint8_t)(in.tm_mon + 1)));
    Wire.write(dec2bcd((uint8_t)yr));
    return (Wire.endTransmission() == 0);
  }

  bool seedSystemClock() {
    struct tm tmLocal;
    if (!readTime(tmLocal)) return false;
    if (tmLocal.tm_year + 1900 < 2024) return false;
    time_t epoch = mktime(&tmLocal);
    if (epoch < 1700000000) return false;
    struct timeval tv = { epoch, 0 };
    settimeofday(&tv, nullptr);
    return true;
  }
};

// ======================== DFPlayer Mini / MH2024K-24SS 兼容驱动 ========================
class DFPlayerLite {
public:
  SoftwareSerial* ss = nullptr;
  bool useHwSerial = false;
  bool noChecksum = false;
  uint32_t lastCmdMs = 0;

  void begin() {
    if (ss) { delete ss; ss = nullptr; }
    useHwSerial = false;
    if (!gCfg.soundEnabled) return;
    if (gCfg.dfTxPin == 1) {
      Serial.end();
      Serial.begin(9600);
      useHwSerial = true;
    } else {
      if (gCfg.dfRxPin < 0 || gCfg.dfTxPin < 0) return;
      if (gCfg.dfRxPin == LED_PIN || gCfg.dfTxPin == LED_PIN) return;
      ss = new SoftwareSerial(gCfg.dfRxPin, gCfg.dfTxPin);
      ss->begin(9600);
    }
    sendCmd(0x09, 0x0002); // 选择 TF 卡
    delay(150);
    sendCmd(0x1A, 0x0000); // 开启 DAC 出力
    delay(100);
    setVolume(gCfg.volume);
  }

  void sendCmd(uint8_t cmd, uint16_t param) {
    if (!gCfg.soundEnabled) return;
    Stream* port = useHwSerial ? (Stream*)&Serial : (Stream*)ss;
    if (!port) return;
    uint32_t now = millis();
    if (lastCmdMs > 0 && now - lastCmdMs < 80) delay(80 - (now - lastCmdMs));
    lastCmdMs = millis();

    if (noChecksum) {
      uint8_t pkt8[8] = {
        0x7E, 0xFF, 0x06, cmd, 0x00,
        (uint8_t)((param >> 8) & 0xFF), (uint8_t)(param & 0xFF), 0xEF
      };
      port->write(pkt8, 8);
      return;
    }
    uint8_t pkt[10] = {
      0x7E, 0xFF, 0x06, cmd, 0x00,
      (uint8_t)((param >> 8) & 0xFF), (uint8_t)(param & 0xFF),
      0x00, 0x00, 0xEF
    };
    uint16_t sum = 0;
    for (int i = 1; i <= 6; i++) sum += pkt[i];
    uint16_t chk = 0xFFFF - sum + 1;
    pkt[7] = (chk >> 8) & 0xFF;
    pkt[8] = chk & 0xFF;
    port->write(pkt, 10);
  }

  void setVolume(uint8_t vol) {
    gCfg.volume = (uint8_t)constrain((int)vol, 0, 30);
    sendCmd(0x06, gCfg.volume);
  }

  // 默认使用 0x12 播放 TF 卡 /mp3/000N*.mp3
  void playTrack(uint16_t track, bool mp3Folder = true) {
    if (track == 0) return;
    sendCmd(mp3Folder ? 0x12 : 0x03, track);
  }

  void playFolder(uint8_t folder, uint8_t track) {
    if (track == 0) return;
    sendCmd(0x0F, ((uint16_t)folder << 8) | track);
  }

  void nextTrack() { sendCmd(0x01, 0); }
  void prevTrack() { sendCmd(0x02, 0); }
  void stop() { sendCmd(0x16, 0); }

  static bool probePins(int8_t rxPin, int8_t txPin, uint8_t &replyCmd, uint16_t &replyParam, uint16_t &fileCount) {
    replyCmd = 0; replyParam = 0; fileCount = 0;
    SoftwareSerial* testSs = nullptr;
    Stream* port = nullptr;
    bool hw = (txPin == 1 && rxPin == 3);
    if (hw) {
      Serial.end();
      Serial.begin(9600);
      port = &Serial;
    } else {
      testSs = new SoftwareSerial(rxPin, txPin);
      testSs->begin(9600);
      port = testSs;
    }
    auto sendRaw = [&](uint8_t cmd, uint16_t param) {
      while (port->available()) port->read();
      uint8_t pkt[10] = {
        0x7E, 0xFF, 0x06, cmd, 0x00,
        (uint8_t)((param >> 8) & 0xFF), (uint8_t)(param & 0xFF),
        0x00, 0x00, 0xEF
      };
      uint16_t sum = 0;
      for (int i = 1; i <= 6; i++) sum += pkt[i];
      uint16_t chk = 0xFFFF - sum + 1;
      pkt[7] = (chk >> 8) & 0xFF;
      pkt[8] = chk & 0xFF;
      port->write(pkt, 10);
    };
    auto readReply = [&](uint8_t &outCmd, uint16_t &outParam) -> bool {
      uint8_t buf[10];
      uint8_t idx = 0;
      uint32_t t0 = millis();
      while (millis() - t0 < 180) {
        if (port->available()) {
          uint8_t b = port->read();
          if (idx == 0 && b != 0x7E) continue;
          buf[idx++] = b;
          if (idx == 10) {
            if (buf[1] == 0xFF && buf[9] == 0xEF) {
              outCmd = buf[3];
              outParam = ((uint16_t)buf[5] << 8) | buf[6];
              return true;
            }
            idx = 0;
          }
        }
        yield();
      }
      return false;
    };

    bool ok = false;
    sendRaw(0x42, 0);
    if (readReply(replyCmd, replyParam)) ok = true;
    sendRaw(0x48, 0);
    uint8_t c2 = 0; uint16_t p2 = 0;
    if (readReply(c2, p2)) {
      ok = true;
      if (c2 == 0x48) fileCount = p2;
      if (!replyCmd) { replyCmd = c2; replyParam = p2; }
    }
    if (testSs) { testSs->end(); delete testSs; }
    return ok;
  }
};

// ======================== 3 颗实体按键消抖引擎 ========================
enum BtnEvent : uint8_t {
  BTN_NONE = 0,
  BTN_SHORT = 1,
  BTN_LONG = 2
};

struct ButtonState {
  int8_t pin = -1;
  bool activeHigh = false;
  bool lastRaw = false;
  bool stable = false;
  bool longFired = false;
  uint32_t lastBounceMs = 0;
  uint32_t pressStartMs = 0;
};

class ButtonManager {
public:
  ButtonState btn[3]; // 0=左, 1=中, 2=右

  static bool isValidBtnPin(int8_t pin) {
    return (pin == 0 || pin == 2 || pin == 5 || pin == 12 || pin == 13 || pin == 14 || pin == 15 || pin == 16);
  }

  void configureOne(uint8_t idx, int8_t pin, bool activeHigh) {
    btn[idx].pin = isValidBtnPin(pin) ? pin : -1;
    btn[idx].activeHigh = activeHigh;
    btn[idx].stable = false;
    btn[idx].lastRaw = false;
    btn[idx].longFired = false;
    if (btn[idx].pin >= 0) {
      if (btn[idx].pin == 16 || btn[idx].pin == 15 || activeHigh) {
        pinMode(btn[idx].pin, INPUT);
      } else {
        pinMode(btn[idx].pin, INPUT_PULLUP);
      }
    }
  }

  void begin() {
    configureOne(0, gCfg.btnLeftPin, gCfg.btnLeftHigh);
    configureOne(1, gCfg.btnMidPin, gCfg.btnMidHigh);
    configureOne(2, gCfg.btnRightPin, gCfg.btnRightHigh);
  }

  BtnEvent poll(uint8_t idx) {
    if (idx >= 3 || btn[idx].pin < 0) return BTN_NONE;
    if (gCfg.soundEnabled && (btn[idx].pin == gCfg.dfRxPin || btn[idx].pin == gCfg.dfTxPin)) {
      return BTN_NONE;
    }
    bool raw = (digitalRead(btn[idx].pin) == (btn[idx].activeHigh ? HIGH : LOW));
    uint32_t now = millis();
    if (raw != btn[idx].lastRaw) {
      btn[idx].lastRaw = raw;
      btn[idx].lastBounceMs = now;
    }
    if (now - btn[idx].lastBounceMs < 35) return BTN_NONE;

    if (raw != btn[idx].stable) {
      btn[idx].stable = raw;
      if (raw) {
        btn[idx].pressStartMs = now;
        btn[idx].longFired = false;
      } else if (!btn[idx].longFired && (now - btn[idx].pressStartMs >= 35)) {
        return BTN_SHORT;
      }
    } else if (raw && !btn[idx].longFired && (now - btn[idx].pressStartMs >= 750)) {
      btn[idx].longFired = true;
      return BTN_LONG;
    }
    return BTN_NONE;
  }

  bool isPressed(uint8_t idx) const {
    return (idx < 3 && btn[idx].stable);
  }
};

// ======================== LittleFS 掉电安全持久化（原子写入 + 双备份恢复） ========================
inline void loadCanvasPreset(uint8_t preset);

inline bool parseConfigFile(const char* path) {
  if (!LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  if (!f || f.size() < 10) { if (f) f.close(); return false; }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err != DeserializationError::Ok) return false;

  strlcpy(gCfg.wifiSsid, doc["wifiSsid"] | "", sizeof(gCfg.wifiSsid));
  strlcpy(gCfg.wifiPass, doc["wifiPass"] | "", sizeof(gCfg.wifiPass));
  gCfg.matrixLayout = doc["matrixLayout"] | 0;
  gCfg.brightness = constrain((int)(doc["brightness"] | 55), 5, 180);
  gCfg.mode = (doc["mode"] | 0) % MODE_COUNT;
  gCfg.clockStyle = doc["clockStyle"] | 0;
  gCfg.clockShowSec = doc["clockShowSec"] | false;
  gCfg.clockShowDate = doc["clockShowDate"] | true;
  gCfg.clockDateIcon = doc["clockDateIcon"] | 1;
  gCfg.tzOffset = doc["tzOffset"] | 8;
  gCfg.fxIndex = doc["fxIndex"] | 0;
  gCfg.gameIndex = doc["gameIndex"] | 0;
  gCfg.pomoFocusMin = constrain((int)(doc["pomoFocusMin"] | 25), 1, 99);
  gCfg.pomoBreakMin = constrain((int)(doc["pomoBreakMin"] | 5), 1, 60);
  strlcpy(gCfg.marqueeText, doc["marqueeText"] | "HELLO PIXELBOX!", sizeof(gCfg.marqueeText));
  gCfg.marqueeIcon = doc["marqueeIcon"] | 1;
  gCfg.marqueeSpeed = constrain((int)(doc["marqueeSpeed"] | 65), 20, 200);
  gCfg.marqueeColor = (uint32_t)(doc["marqueeColor"] | 0UL);
  gCfg.btnLeftPin = doc["btnLeftPin"] | 16;
  gCfg.btnLeftHigh = doc["btnLeftHigh"] | true;
  gCfg.btnMidPin = doc["btnMidPin"] | 2;
  gCfg.btnMidHigh = doc["btnMidHigh"] | false;
  gCfg.btnRightPin = doc["btnRightPin"] | 15;
  gCfg.btnRightHigh = doc["btnRightHigh"] | true;
  gCfg.rtcSdaPin = doc["rtcSdaPin"] | -1;
  gCfg.rtcSclPin = doc["rtcSclPin"] | -1;
  gCfg.nightEnabled = doc["nightEnabled"] | false;
  gCfg.nightStartH = constrain((int)(doc["nightStartH"] | 23), 0, 23);
  gCfg.nightStartM = constrain((int)(doc["nightStartM"] | 0), 0, 59);
  gCfg.nightEndH = constrain((int)(doc["nightEndH"] | 7), 0, 23);
  gCfg.nightEndM = constrain((int)(doc["nightEndM"] | 30), 0, 59);
  gCfg.nightAction = (doc["nightAction"] | 0) & 1;
  gCfg.nightBright = constrain((int)(doc["nightBright"] | 8), 5, 40);
  gCfg.soundEnabled = doc["soundEnabled"] | false;
  gCfg.volume = constrain((int)(doc["volume"] | 18), 0, 30);
  gCfg.dfRxPin = doc["dfRxPin"] | 13;
  gCfg.dfTxPin = doc["dfTxPin"] | 14;
  gCfg.carouselEnabled = doc["carouselEnabled"] | false;
  gCfg.carouselMask = doc["carouselMask"] | 0x87;
  gCfg.carouselSec = (uint16_t)constrain((int)(doc["carouselSec"] | 15), 5, 300);
  gCfg.weatherEnabled = doc["weatherEnabled"] | true;
  strlcpy(gCfg.weatherCity, doc["weatherCity"] | "Beijing", sizeof(gCfg.weatherCity));
  gCfg.weatherLat = doc["weatherLat"] | 39.9042f;
  gCfg.weatherLon = doc["weatherLon"] | 116.4074f;
  return true;
}

inline void saveConfig() {
  JsonDocument doc;
  doc["wifiSsid"] = gCfg.wifiSsid;
  doc["wifiPass"] = gCfg.wifiPass;
  doc["matrixLayout"] = gCfg.matrixLayout;
  doc["brightness"] = gCfg.brightness;
  doc["mode"] = gCfg.mode;
  doc["clockStyle"] = gCfg.clockStyle;
  doc["clockShowSec"] = gCfg.clockShowSec;
  doc["clockShowDate"] = gCfg.clockShowDate;
  doc["clockDateIcon"] = gCfg.clockDateIcon;
  doc["tzOffset"] = gCfg.tzOffset;
  doc["fxIndex"] = gCfg.fxIndex;
  doc["gameIndex"] = gCfg.gameIndex;
  doc["pomoFocusMin"] = gCfg.pomoFocusMin;
  doc["pomoBreakMin"] = gCfg.pomoBreakMin;
  doc["marqueeText"] = gCfg.marqueeText;
  doc["marqueeIcon"] = gCfg.marqueeIcon;
  doc["marqueeSpeed"] = gCfg.marqueeSpeed;
  doc["marqueeColor"] = gCfg.marqueeColor;
  doc["btnLeftPin"] = gCfg.btnLeftPin;
  doc["btnLeftHigh"] = gCfg.btnLeftHigh;
  doc["btnMidPin"] = gCfg.btnMidPin;
  doc["btnMidHigh"] = gCfg.btnMidHigh;
  doc["btnRightPin"] = gCfg.btnRightPin;
  doc["btnRightHigh"] = gCfg.btnRightHigh;
  doc["rtcSdaPin"] = gCfg.rtcSdaPin;
  doc["rtcSclPin"] = gCfg.rtcSclPin;
  doc["nightEnabled"] = gCfg.nightEnabled;
  doc["nightStartH"] = gCfg.nightStartH;
  doc["nightStartM"] = gCfg.nightStartM;
  doc["nightEndH"] = gCfg.nightEndH;
  doc["nightEndM"] = gCfg.nightEndM;
  doc["nightAction"] = gCfg.nightAction;
  doc["nightBright"] = gCfg.nightBright;
  doc["soundEnabled"] = gCfg.soundEnabled;
  doc["volume"] = gCfg.volume;
  doc["dfRxPin"] = gCfg.dfRxPin;
  doc["dfTxPin"] = gCfg.dfTxPin;
  doc["carouselEnabled"] = gCfg.carouselEnabled;
  doc["carouselMask"] = gCfg.carouselMask;
  doc["carouselSec"] = gCfg.carouselSec;
  doc["weatherEnabled"] = gCfg.weatherEnabled;
  doc["weatherCity"] = gCfg.weatherCity;
  doc["weatherLat"] = gCfg.weatherLat;
  doc["weatherLon"] = gCfg.weatherLon;

  File f = LittleFS.open("/config.tmp", "w");
  if (!f) return;
  size_t written = serializeJson(doc, f);
  f.close();
  if (written < 10) {
    LittleFS.remove("/config.tmp");
    return;
  }
  if (LittleFS.exists("/config.json")) {
    LittleFS.remove("/config.bak");
    LittleFS.rename("/config.json", "/config.bak");
  }
  LittleFS.rename("/config.tmp", "/config.json");
}

inline void loadConfig() {
  if (parseConfigFile("/config.json")) return;
  if (parseConfigFile("/config.tmp") || parseConfigFile("/config.bak")) {
    saveConfig();
  }
}

inline bool readCanvasFile(const char* path) {
  if (!LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  if (!f || f.size() != sizeof(gCanvas)) { if (f) f.close(); return false; }
  size_t n = f.read((uint8_t*)gCanvas, sizeof(gCanvas));
  f.close();
  return (n == sizeof(gCanvas));
}

inline void saveCanvas() {
  File f = LittleFS.open("/canvas.tmp", "w");
  if (!f) return;
  size_t n = f.write((uint8_t*)gCanvas, sizeof(gCanvas));
  f.close();
  if (n != sizeof(gCanvas)) {
    LittleFS.remove("/canvas.tmp");
    return;
  }
  if (LittleFS.exists("/canvas.bin")) {
    LittleFS.remove("/canvas.bak");
    LittleFS.rename("/canvas.bin", "/canvas.bak");
  }
  LittleFS.rename("/canvas.tmp", "/canvas.bin");
}

inline void loadCanvas() {
  if (readCanvasFile("/canvas.bin")) return;
  if (readCanvasFile("/canvas.tmp") || readCanvasFile("/canvas.bak")) {
    saveCanvas();
    return;
  }
  loadCanvasPreset(0);
}

extern DFPlayerLite gAudio;
extern ButtonManager gBtns;
extern DS3231Lite gRtc;
