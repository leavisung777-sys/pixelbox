#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ESP8266mDNS.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <time.h>
#include <coredecls.h>

#include "config.h"
#include "gfx.h"
#include "hardware.h"
#include "modes.h"
#include "webui.h"

PixelBoxConfig gCfg;
WeatherState gWeather;
NotifyState gNotify;
uint8_t gCanvas[MATRIX_W][MATRIX_H][3];

MatrixGfx gGfx;
DFPlayerLite gAudio;
ButtonManager gBtns;
DS3231Lite gRtc;

ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;
DNSServer dnsServer;

bool gApMode = false;
bool gScreenOn = true;
uint32_t gLastFrameMs = 0;
uint32_t gPendingRebootMs = 0;
uint32_t gPendingApMs = 0;
uint8_t gCanvasPresetIdx = 0;
uint32_t gComboHoldStartMs = 0;
bool gComboSuppress = false;

// 3 秒防抖延迟落盘 + 上电限流软启动 + 夜间模式 + RTC 同步状态
bool gCfgDirty = false;
uint32_t gCfgDirtyMs = 0;
uint8_t gSoftBright = 20;
bool gSoftRampDone = false;
bool gMdnsStarted = false;
volatile bool gNeedSyncRtc = false;
bool gInNightWindow = false;
bool gNightOverride = false;
uint32_t gLastNightCheckMs = 0;
uint32_t gLastCarouselMs = 0;
uint32_t gBootConnectedMs = 0;

// 开机短动画 & IP 播报状态
bool gBootBannerActive = false;
char gBootBannerText[40] = "";
uint32_t gBootBannerEndMs = 0;

// PWA 应用图标与清单（存 Flash PROGMEM，手机添加到主屏幕可直接获得像素盒图标与全屏体验）
static const char PWA_MANIFEST[] PROGMEM = R"rawliteral({"name":"PixelBox 极客像素盒","short_name":"PixelBox","start_url":"/","display":"standalone","background_color":"#090d16","theme_color":"#090d16","icons":[{"src":"/icon.svg","sizes":"any","type":"image/svg+xml","purpose":"any maskable"}]})rawliteral";

static const char PWA_ICON_SVG[] PROGMEM = R"rawliteral(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128"><defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#00e5ff"/><stop offset="1" stop-color="#a855f7"/></linearGradient></defs><rect width="128" height="128" rx="28" fill="#090d16"/><rect x="8" y="8" width="112" height="112" rx="22" fill="#131b2e" stroke="url(#g)" stroke-width="4"/><g fill="#1e293b"><rect x="18" y="42" width="12" height="12" rx="3"/><rect x="34" y="42" width="12" height="12" rx="3"/><rect x="50" y="42" width="12" height="12" rx="3"/><rect x="66" y="42" width="12" height="12" rx="3"/><rect x="82" y="42" width="12" height="12" rx="3"/><rect x="98" y="42" width="12" height="12" rx="3"/><rect x="18" y="58" width="12" height="12" rx="3"/><rect x="34" y="58" width="12" height="12" rx="3"/><rect x="50" y="58" width="12" height="12" rx="3"/><rect x="66" y="58" width="12" height="12" rx="3"/><rect x="82" y="58" width="12" height="12" rx="3"/><rect x="98" y="58" width="12" height="12" rx="3"/><rect x="18" y="74" width="12" height="12" rx="3"/><rect x="34" y="74" width="12" height="12" rx="3"/><rect x="50" y="74" width="12" height="12" rx="3"/><rect x="66" y="74" width="12" height="12" rx="3"/><rect x="82" y="74" width="12" height="12" rx="3"/><rect x="98" y="74" width="12" height="12" rx="3"/></g><g fill="#00e5ff"><rect x="18" y="42" width="12" height="12" rx="3"/><rect x="34" y="42" width="12" height="12" rx="3"/><rect x="18" y="58" width="12" height="12" rx="3"/><rect x="34" y="58" width="12" height="12" rx="3"/><rect x="18" y="74" width="12" height="12" rx="3"/></g><g fill="#fb7185"><rect x="50" y="58" width="12" height="12" rx="3"/></g><g fill="#a855f7"><rect x="66" y="42" width="12" height="12" rx="3"/><rect x="82" y="42" width="12" height="12" rx="3"/><rect x="66" y="58" width="12" height="12" rx="3"/><rect x="82" y="58" width="12" height="12" rx="3"/><rect x="98" y="58" width="12" height="12" rx="3"/><rect x="66" y="74" width="12" height="12" rx="3"/><rect x="82" y="74" width="12" height="12" rx="3"/><rect x="98" y="74" width="12" height="12" rx="3"/></g></svg>)rawliteral";

// 轻量纯 HTTP 天气拉取（使用 Open-Meteo 免费免 Key 接口，避免 TLS 占用宝贵 RAM/IRAM）
static bool fetchWeatherNow() {
  if (gApMode || WiFi.status() != WL_CONNECTED || !gCfg.weatherEnabled) return false;
  WiFiClient client;
  client.setTimeout(2200);
  if (!client.connect("api.open-meteo.com", 80)) return false;

  char path[180];
  snprintf(path, sizeof(path),
           "/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,relative_humidity_2m,weather_code,is_day&timezone=auto",
           gCfg.weatherLat, gCfg.weatherLon);
  client.print(F("GET "));
  client.print(path);
  client.print(F(" HTTP/1.0\r\nHost: api.open-meteo.com\r\nUser-Agent: PixelBox/2.1\r\nConnection: close\r\n\r\n"));

  uint32_t t0 = millis();
  while (client.connected() && !client.available() && millis() - t0 < 2500) {
    delay(5);
    yield();
  }
  if (!client.available()) { client.stop(); return false; }

  // 跳过 HTTP 响应头
  bool headerEnd = false;
  while (client.connected() || client.available()) {
    String line = client.readStringUntil('\n');
    if (line == "\r" || line.length() == 0) { headerEnd = true; break; }
    if (millis() - t0 > 3200) break;
    yield();
  }
  if (!headerEnd) { client.stop(); return false; }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, client);
  client.stop();
  if (err != DeserializationError::Ok) return false;

  JsonObject cur = doc["current"];
  if (cur.isNull() || cur["temperature_2m"].isNull()) return false;
  gWeather.temp = cur["temperature_2m"].as<float>();
  gWeather.humidity = (int8_t)constrain((int)roundf(cur["relative_humidity_2m"].as<float>()), 0, 100);
  gWeather.wmoCode = (uint8_t)(cur["weather_code"] | 0);
  gWeather.isDay = (cur["is_day"] | 1) != 0;
  gWeather.valid = true;
  gWeather.lastFetchMs = millis();
  gWeather.needFetch = false;
  return true;
}

static void updateCarousel(uint32_t now) {
  if (!gCfg.carouselEnabled || gApMode || !gScreenOn || gNotify.active || gBootBannerActive) return;
  // 番茄钟运行中或游戏进行中自动暂停轮播，避免打断当前交互
  if (gCfg.mode == MODE_POMODORO && gPomo.running) return;
  if (gCfg.mode == MODE_GAME && !gGame.gameOver) return;

  uint8_t mask = gCfg.carouselMask;
  if (mask == 0) return;
  uint8_t enabledCnt = 0;
  for (uint8_t i = 0; i < MODE_COUNT; i++) if (mask & (1 << i)) enabledCnt++;
  if (enabledCnt < 2) return;

  uint32_t intervalMs = (uint32_t)constrain((int)gCfg.carouselSec, 5, 300) * 1000UL;
  if (now - gLastCarouselMs < intervalMs) return;
  gLastCarouselMs = now;

  for (uint8_t step = 1; step <= MODE_COUNT; step++) {
    uint8_t nxt = (gCfg.mode + step) % MODE_COUNT;
    if (mask & (1 << nxt)) {
      gCfg.mode = nxt;
      if (gCfg.mode == MODE_MARQUEE) resetMarquee();
      if (gCfg.mode == MODE_GAME) gameReset();
      break;
    }
  }
}

static bool isNowInNightWindow() {
  time_t t = time(nullptr);
  if (t < 1700000000) return false;
  struct tm* ti = localtime(&t);
  int cur = ti->tm_hour * 60 + ti->tm_min;
  int st = gCfg.nightStartH * 60 + gCfg.nightStartM;
  int en = gCfg.nightEndH * 60 + gCfg.nightEndM;
  if (st == en) return false;
  return (st < en) ? (cur >= st && cur < en) : (cur >= st || cur < en);
}

static uint8_t targetActiveBrightness() {
  if (gCfg.nightEnabled && gInNightWindow && gCfg.nightAction == 0 && !gNightOverride) {
    return gCfg.nightBright;
  }
  return gCfg.brightness;
}

static void applyActiveBrightnessNow() {
  uint8_t tb = targetActiveBrightness();
  gGfx.strip.setBrightness(tb);
  gGfx.dirtyForce = true;
  gSoftBright = tb;
  gSoftRampDone = true;
}

static void updateNightSchedule(bool force = false) {
  uint32_t now = millis();
  if (!force && now - gLastNightCheckMs < 1500) return;
  gLastNightCheckMs = now;

  bool inNight = gCfg.nightEnabled && isNowInNightWindow();
  if (inNight && !gInNightWindow) {
    // 刚刚进入夜间时段
    gInNightWindow = true;
    gNightOverride = false;
    if (gCfg.nightAction == 1) {
      gScreenOn = false;
    } else {
      applyActiveBrightnessNow();
    }
  } else if (!inNight && gInNightWindow) {
    // 早晨结束夜间时段，自动恢复白天亮屏和亮度
    gInNightWindow = false;
    gNightOverride = false;
    gScreenOn = true;
    applyActiveBrightnessNow();
  } else if (force) {
    if (inNight && !gNightOverride) {
      if (gCfg.nightAction == 1) gScreenOn = false;
      else { gScreenOn = true; applyActiveBrightnessNow(); }
    } else if (!inNight) {
      gNightOverride = false;
      applyActiveBrightnessNow();
    }
  }
}

static void markConfigDirty() {
  gCfgDirty = true;
  gCfgDirtyMs = millis();
}

static void flushConfigNow() {
  gCfgDirty = false;
  saveConfig();
}

static void sendJsonOk(const char* msg = nullptr) {
  server.keepAlive(false);
  JsonDocument doc;
  doc["ok"] = true;
  doc["mode"] = gCfg.mode;
  if (msg) doc["msg"] = msg;
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json; charset=utf-8", out);
}

static void sendJsonRaw(int code, const String& out) {
  server.keepAlive(false);
  server.send(code, "application/json; charset=utf-8", out);
}

static void sendBinaryRam(const void* data, size_t len) {
  server.keepAlive(false);
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(len);
  server.send(200, "application/octet-stream", "");
  server.sendContent((const char*)data, len);
}

static void startBanner(const char* text, uint32_t durationMs) {
  strlcpy(gBootBannerText, text, sizeof(gBootBannerText));
  gBootBannerActive = true;
  gBootBannerEndMs = millis() + durationMs;
  resetMarquee();
}

static void enterApPortal() {
  gApMode = true;
  gScreenOn = true;
  WiFi.disconnect(false);
  WiFi.mode(WIFI_AP_STA); // AP+STA 模式，确保在配网热点里也能扫描附近 Wi-Fi
  WiFi.softAP("PixelBox-Setup");
  dnsServer.stop();
  dnsServer.start(53, "*", WiFi.softAPIP());
  Serial.println(F("AP Mode: PixelBox-Setup -> 192.168.4.1"));
  startBanner("AP PIXELBOX 192.168.4.1", 12000);
}

static void connectWiFi() {
  WiFi.mode(WIFI_STA);
  gApMode = false;

  // 若配置文件尚未写入 Wi-Fi，优先尝试继承芯片闪存里原有已连接的 Wi-Fi，避免重复配网
  if (strlen(gCfg.wifiSsid) == 0) {
    String sdkSsid = WiFi.SSID();
    String sdkPass = WiFi.psk();
    if (sdkSsid.length() > 0 && sdkSsid.length() < sizeof(gCfg.wifiSsid)) {
      strlcpy(gCfg.wifiSsid, sdkSsid.c_str(), sizeof(gCfg.wifiSsid));
      strlcpy(gCfg.wifiPass, sdkPass.c_str(), sizeof(gCfg.wifiPass));
    }
  }
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_NONE_SLEEP); // 关闭 Wi-Fi 节能休眠，降低局域网交互延迟

  if (strlen(gCfg.wifiSsid) > 0) {
    WiFi.hostname("PixelBox");
    WiFi.begin(gCfg.wifiSsid, gCfg.wifiPass);
    uint32_t start = millis();
    int frame = 0;
    while (WiFi.status() != WL_CONNECTED && millis() - start < 14000) {
      gGfx.clear();
      gGfx.drawIcon(10, 0, 0);
      gGfx.drawText3x5(10, 1, "WIFI", 0, 210, 255);
      int bar = (frame++ % 20);
      gGfx.fillRect(10, 7, bar, 1, 0, 230, 180);
      gGfx.show();
      delay(120);
      yield();
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    saveConfig();
    configTime((long)gCfg.tzOffset * 3600L, 0, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
    if (MDNS.begin("pixelbox")) {
      MDNS.addService("http", "tcp", 80);
      gMdnsStarted = true;
    }
    String ip = WiFi.localIP().toString();
    Serial.print(F("WiFi connected! IP: "));
    Serial.println(ip);
    gBootConnectedMs = millis();
    gWeather.needFetch = true;
    char banner[40];
    snprintf(banner, sizeof(banner), "IP %s", ip.c_str());
    startBanner(banner, 8500);
  } else {
    enterApPortal();
  }
}

static void setupRoutes() {
  server.on("/", HTTP_GET, []() {
    server.keepAlive(false);
    server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on("/manifest.webmanifest", HTTP_GET, []() {
    server.keepAlive(false);
    server.sendHeader("Cache-Control", "max-age=86400");
    server.send_P(200, "application/manifest+json; charset=utf-8", PWA_MANIFEST);
  });

  server.on("/icon.svg", HTTP_GET, []() {
    server.keepAlive(false);
    server.sendHeader("Cache-Control", "max-age=86400");
    server.send_P(200, "image/svg+xml", PWA_ICON_SVG);
  });

  // Captive portal 跳转
  server.onNotFound([]() {
    server.keepAlive(false);
    if (gApMode) {
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "");
    } else {
      server.send(404, "application/json", "{\"ok\":false,\"msg\":\"Not Found\"}");
    }
  });

  server.on("/api/config", HTTP_GET, []() {
    JsonDocument doc;
    doc["wifiSsid"] = gCfg.wifiSsid;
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
    doc["rtcOk"] = gRtc.ready;
    doc["rtcSda"] = gRtc.sdaPin;
    doc["rtcScl"] = gRtc.sclPin;
    if (gRtc.ready) {
      struct tm rtm;
      if (gRtc.readTime(rtm)) {
        char rbuf[24];
        snprintf(rbuf, sizeof(rbuf), "%04d-%02d-%02d %02d:%02d:%02d",
                 rtm.tm_year + 1900, rtm.tm_mon + 1, rtm.tm_mday,
                 rtm.tm_hour, rtm.tm_min, rtm.tm_sec);
        doc["rtcTime"] = rbuf;
      }
    }
    char nSt[8], nEn[8];
    snprintf(nSt, sizeof(nSt), "%02u:%02u", gCfg.nightStartH, gCfg.nightStartM);
    snprintf(nEn, sizeof(nEn), "%02u:%02u", gCfg.nightEndH, gCfg.nightEndM);
    doc["nightEnabled"] = gCfg.nightEnabled;
    doc["nightStart"] = nSt;
    doc["nightEnd"] = nEn;
    doc["nightAction"] = gCfg.nightAction;
    doc["nightBright"] = gCfg.nightBright;
    doc["inNight"] = (gCfg.nightEnabled && gInNightWindow && !gNightOverride);
    doc["mdns"] = "pixelbox.local";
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
    doc["weatherValid"] = gWeather.valid;
    doc["weatherTemp"] = gWeather.temp;
    doc["weatherHum"] = gWeather.humidity;
    doc["weatherCode"] = gWeather.wmoCode;
    doc["weatherIsDay"] = gWeather.isDay;
    doc["ap"] = gApMode;
    doc["screenOn"] = gScreenOn;
    doc["ip"] = gApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    doc["rssi"] = gApMode ? 0 : WiFi.RSSI();
    doc["heap"] = ESP.getFreeHeap();
    doc["pomoRun"] = gPomo.running;
    doc["pomoBrk"] = gPomo.isBreak;
    doc["pomoRem"] = gPomo.remainSec;
    String out;
    serializeJson(doc, out);
    sendJsonRaw(200, out);
  });

  server.on("/api/set", HTTP_POST, []() {
    JsonDocument doc;
    if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok) {
      sendJsonRaw(400, "{\"ok\":false,\"msg\":\"JSON格式错误\"}");
      return;
    }
    bool reinitBtns = false;
    bool reinitAudio = false;
    bool needSave = doc["save"] | false;

    if (!doc["screenOn"].isNull()) {
      gScreenOn = (bool)doc["screenOn"];
      if (gInNightWindow) gNightOverride = true;
      if (!gScreenOn) { gGfx.clear(); gGfx.show(); }
      else { applyActiveBrightnessNow(); }
    }
    if (!doc["mode"].isNull()) {
      gCfg.mode = ((uint8_t)doc["mode"]) % MODE_COUNT;
      gScreenOn = true;
      gBootBannerActive = false;
      gLastCarouselMs = millis();
      if (gCfg.mode == MODE_MARQUEE) resetMarquee();
      if (gCfg.mode == MODE_GAME) gameReset();
      if (gCfg.mode == MODE_WEATHER && !gWeather.valid) gWeather.needFetch = true;
      needSave = true;
    }
    if (!doc["brightness"].isNull()) {
      gGfx.setBrightness((uint8_t)doc["brightness"]);
      if (gInNightWindow) gNightOverride = true;
      gSoftBright = gCfg.brightness;
      gSoftRampDone = true;
      needSave = true;
    }
    if (!doc["matrixLayout"].isNull()) {
      gCfg.matrixLayout = ((uint8_t)doc["matrixLayout"]) & 0x07;
      gGfx.dirtyForce = true;
      needSave = true;
    }
    if (!doc["clockStyle"].isNull()) { gCfg.clockStyle = (uint8_t)doc["clockStyle"]; needSave = true; }
    if (!doc["clockShowSec"].isNull()) { gCfg.clockShowSec = (bool)doc["clockShowSec"]; needSave = true; }
    if (!doc["clockShowDate"].isNull()) { gCfg.clockShowDate = (bool)doc["clockShowDate"]; needSave = true; }
    if (!doc["clockDateIcon"].isNull()) {
      gCfg.clockDateIcon = ((uint8_t)doc["clockDateIcon"]) % 10;
      previewClockDate(4000);
      needSave = true;
    }
    if (!doc["tzOffset"].isNull()) {
      gCfg.tzOffset = (int8_t)constrain((int)doc["tzOffset"], -12, 14);
      configTime((long)gCfg.tzOffset * 3600L, 0, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
      needSave = true;
    }
    if (!doc["fxIndex"].isNull()) { gCfg.fxIndex = ((uint8_t)doc["fxIndex"]) % 5; needSave = true; }
    if (!doc["marqueeText"].isNull()) {
      strlcpy(gCfg.marqueeText, doc["marqueeText"] | "PIXELBOX", sizeof(gCfg.marqueeText));
      resetMarquee();
      needSave = true;
    }
    if (!doc["marqueeIcon"].isNull()) { gCfg.marqueeIcon = (uint8_t)doc["marqueeIcon"]; needSave = true; }
    if (!doc["marqueeSpeed"].isNull()) { gCfg.marqueeSpeed = constrain((int)doc["marqueeSpeed"], 20, 200); needSave = true; }
    if (!doc["marqueeColor"].isNull()) { gCfg.marqueeColor = (uint32_t)doc["marqueeColor"]; needSave = true; }

    if (!doc["btnLeftPin"].isNull()) { gCfg.btnLeftPin = (int8_t)doc["btnLeftPin"]; reinitBtns = true; }
    if (!doc["btnLeftHigh"].isNull()) { gCfg.btnLeftHigh = (bool)doc["btnLeftHigh"]; reinitBtns = true; }
    if (!doc["btnMidPin"].isNull()) { gCfg.btnMidPin = (int8_t)doc["btnMidPin"]; reinitBtns = true; }
    if (!doc["btnMidHigh"].isNull()) { gCfg.btnMidHigh = (bool)doc["btnMidHigh"]; reinitBtns = true; }
    if (!doc["btnRightPin"].isNull()) { gCfg.btnRightPin = (int8_t)doc["btnRightPin"]; reinitBtns = true; }
    if (!doc["btnRightHigh"].isNull()) { gCfg.btnRightHigh = (bool)doc["btnRightHigh"]; reinitBtns = true; }

    bool nightChanged = false;
    if (!doc["nightEnabled"].isNull()) { gCfg.nightEnabled = (bool)doc["nightEnabled"]; nightChanged = true; }
    if (!doc["nightStart"].isNull()) {
      const char* s = doc["nightStart"] | "23:00";
      int hh = 23, mm = 0;
      if (sscanf(s, "%d:%d", &hh, &mm) == 2) {
        gCfg.nightStartH = constrain(hh, 0, 23);
        gCfg.nightStartM = constrain(mm, 0, 59);
        nightChanged = true;
      }
    }
    if (!doc["nightEnd"].isNull()) {
      const char* s = doc["nightEnd"] | "07:30";
      int hh = 7, mm = 30;
      if (sscanf(s, "%d:%d", &hh, &mm) == 2) {
        gCfg.nightEndH = constrain(hh, 0, 23);
        gCfg.nightEndM = constrain(mm, 0, 59);
        nightChanged = true;
      }
    }
    if (!doc["nightAction"].isNull()) { gCfg.nightAction = ((uint8_t)doc["nightAction"]) & 1; nightChanged = true; }
    if (!doc["nightBright"].isNull()) { gCfg.nightBright = constrain((int)doc["nightBright"], 5, 40); nightChanged = true; }
    if (nightChanged) {
      gNightOverride = false;
      updateNightSchedule(true);
      needSave = true;
    }

    if (!doc["soundEnabled"].isNull()) { gCfg.soundEnabled = (bool)doc["soundEnabled"]; reinitAudio = true; }
    if (!doc["volume"].isNull()) { gCfg.volume = constrain((int)doc["volume"], 0, 30); reinitAudio = true; }
    if (!doc["dfRxPin"].isNull()) { gCfg.dfRxPin = (int8_t)doc["dfRxPin"]; reinitAudio = true; }
    if (!doc["dfTxPin"].isNull()) { gCfg.dfTxPin = (int8_t)doc["dfTxPin"]; reinitAudio = true; }

    if (!doc["carouselEnabled"].isNull()) { gCfg.carouselEnabled = (bool)doc["carouselEnabled"]; gLastCarouselMs = millis(); needSave = true; }
    if (!doc["carouselMask"].isNull()) { gCfg.carouselMask = (uint8_t)doc["carouselMask"]; needSave = true; }
    if (!doc["carouselSec"].isNull()) { gCfg.carouselSec = (uint16_t)constrain((int)doc["carouselSec"], 5, 300); gLastCarouselMs = millis(); needSave = true; }

    bool weatherChanged = false;
    if (!doc["weatherEnabled"].isNull()) { gCfg.weatherEnabled = (bool)doc["weatherEnabled"]; weatherChanged = true; }
    if (!doc["weatherCity"].isNull()) { strlcpy(gCfg.weatherCity, doc["weatherCity"] | "Beijing", sizeof(gCfg.weatherCity)); weatherChanged = true; }
    if (!doc["weatherLat"].isNull()) { gCfg.weatherLat = constrain((float)doc["weatherLat"], -90.0f, 90.0f); weatherChanged = true; }
    if (!doc["weatherLon"].isNull()) { gCfg.weatherLon = constrain((float)doc["weatherLon"], -180.0f, 180.0f); weatherChanged = true; }
    if (weatherChanged) { gWeather.needFetch = true; needSave = true; }

    if (reinitBtns) gBtns.begin();
    if (reinitAudio) gAudio.begin();
    // 显式点保存立刻原子落盘；普通操作走 3 秒防抖延迟落盘，接口零阻塞瞬时返回
    if (doc["save"] | false) flushConfigNow();
    else if (needSave) markConfigDirty();
    sendJsonOk("已更新");
  });

  server.on("/api/save", HTTP_POST, []() {
    flushConfigNow();
    sendJsonOk("设置已安全保存到闪存");
  });

  server.on("/api/wifi", HTTP_POST, []() {
    JsonDocument doc;
    if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok) {
      sendJsonRaw(400, "{\"ok\":false}");
      return;
    }
    const char* s = doc["ssid"] | "";
    const char* p = doc["pass"] | "";
    if (strlen(s) > 0) strlcpy(gCfg.wifiSsid, s, sizeof(gCfg.wifiSsid));
    if (strlen(p) > 0) strlcpy(gCfg.wifiPass, p, sizeof(gCfg.wifiPass));
    flushConfigNow();
    sendJsonOk("Wi-Fi已保存，正在重启连接...");
    gPendingRebootMs = millis() + 900;
  });

  // 扫描附近 2.4GHz Wi-Fi（自动按信号强弱排序并去重）
  server.on("/api/wifi/scan", HTTP_GET, []() {
    int n = WiFi.scanNetworks(false, false);
    JsonDocument doc;
    doc["ok"] = true;
    JsonArray arr = doc["nets"].to<JsonArray>();
    if (n > 0) {
      int idxs[24];
      int cnt = min(n, 24);
      for (int i = 0; i < cnt; i++) idxs[i] = i;
      for (int i = 0; i < cnt - 1; i++) {
        for (int j = i + 1; j < cnt; j++) {
          if (WiFi.RSSI(idxs[j]) > WiFi.RSSI(idxs[i])) {
            int tmp = idxs[i]; idxs[i] = idxs[j]; idxs[j] = tmp;
          }
        }
      }
      int added = 0;
      for (int i = 0; i < cnt && added < 12; i++) {
        String s = WiFi.SSID(idxs[i]);
        if (s.length() == 0) continue;
        bool dup = false;
        for (JsonVariant v : arr) {
          if (String(v["ssid"].as<const char*>()) == s) { dup = true; break; }
        }
        if (dup) continue;
        JsonObject o = arr.add<JsonObject>();
        o["ssid"] = s;
        o["rssi"] = WiFi.RSSI(idxs[i]);
        o["enc"] = (WiFi.encryptionType(idxs[i]) != ENC_TYPE_NONE);
        added++;
      }
    }
    WiFi.scanDelete();
    String out;
    serializeJson(doc, out);
    sendJsonRaw(200, out);
  });

  server.on("/api/wifi/ap", HTTP_POST, []() {
    sendJsonOk("正在开启 PixelBox-Setup 配网热点...");
    gPendingApMs = millis() + 400;
  });

  server.on("/api/reboot", HTTP_POST, []() {
    if (gCfgDirty) flushConfigNow();
    sendJsonOk("正在重启...");
    gPendingRebootMs = millis() + 600;
  });

  server.on("/api/pet", HTTP_POST, []() {
    JsonDocument doc;
    deserializeJson(doc, server.arg("plain"));
    const char* act = doc["act"] | "";
    gCfg.mode = MODE_PET;
    gBootBannerActive = false;
    if (strcmp(act, "feed") == 0) { petFeed(); sendJsonOk("已投喂小鱼干!"); }
    else { petPat(); sendJsonOk("小猫开心蹭蹭~"); }
  });

  server.on("/api/pomo", HTTP_POST, []() {
    JsonDocument doc;
    deserializeJson(doc, server.arg("plain"));
    const char* act = doc["act"] | "toggle";
    bool durChanged = false;
    if (!doc["focus"].isNull()) {
      uint8_t nf = constrain((int)doc["focus"], 1, 99);
      if (nf != gCfg.pomoFocusMin) { gCfg.pomoFocusMin = nf; durChanged = true; }
    }
    if (!doc["brk"].isNull()) {
      uint8_t nb = constrain((int)doc["brk"], 1, 60);
      if (nb != gCfg.pomoBreakMin) { gCfg.pomoBreakMin = nb; durChanged = true; }
    }
    gCfg.mode = MODE_POMODORO;
    gBootBannerActive = false;
    if (strcmp(act, "start") == 0) {
      pomoReset(false);
      gPomo.running = true;
      gPomo.lastSecMs = millis();
      markConfigDirty();
      gAudio.playTrack(5);
      sendJsonOk("已按新时长开始专注");
    } else if (strcmp(act, "reset") == 0) {
      pomoReset(false);
      markConfigDirty();
      sendJsonOk("已更新专注时长");
    } else if (strcmp(act, "break") == 0) {
      pomoReset(true);
      gPomo.running = true;
      gPomo.lastSecMs = millis();
      markConfigDirty();
      gAudio.playTrack(5);
      sendJsonOk("已开始休息倒计时");
    } else {
      if (durChanged && !gPomo.running) {
        pomoReset(gPomo.isBreak);
        markConfigDirty();
      }
      pomoToggle();
      sendJsonOk(gPomo.running ? "番茄钟运行中" : "番茄钟已暂停");
    }
  });

  server.on("/api/game", HTTP_POST, []() {
    JsonDocument doc;
    deserializeJson(doc, server.arg("plain"));
    gCfg.mode = MODE_GAME;
    gBootBannerActive = false;
    if (!doc["index"].isNull()) {
      gCfg.gameIndex = ((uint8_t)doc["index"]) % 3;
      gameReset();
      sendJsonOk("切换游戏");
      return;
    }
    const char* act = doc["act"] | "";
    if (strcmp(act, "reset") == 0) {
      gameReset();
      sendJsonOk("重新开始");
      return;
    }
    const char* dir = doc["dir"] | "";
    if (strcmp(dir, "up") == 0) gameInput(GIN_UP);
    else if (strcmp(dir, "down") == 0) gameInput(GIN_DOWN);
    else if (strcmp(dir, "left") == 0) gameInput((gCfg.gameIndex == 0) ? GIN_L_DIR : GIN_LEFT);
    else if (strcmp(dir, "right") == 0) gameInput((gCfg.gameIndex == 0) ? GIN_R_DIR : GIN_RIGHT);
    sendJsonOk();
  });

  server.on("/api/audio", HTTP_POST, []() {
    JsonDocument doc;
    deserializeJson(doc, server.arg("plain"));
    if (!doc["nock"].isNull()) gAudio.noChecksum = (bool)doc["nock"];
    if (!doc["init"].isNull()) { gAudio.sendCmd(0x09, 0x0002); delay(150); gAudio.sendCmd(0x1A, 0x0000); }
    if (!doc["vol"].isNull()) gAudio.setVolume((uint8_t)doc["vol"]);
    bool mp3 = doc["mp3"].isNull() ? true : (bool)doc["mp3"];
    if (!doc["folder"].isNull() && !doc["play"].isNull()) {
      gAudio.playFolder((uint8_t)doc["folder"], (uint8_t)doc["play"]);
    } else if (!doc["play"].isNull()) {
      uint16_t trk = (uint16_t)doc["play"];
      gAudio.playTrack(trk, mp3);
    }
    if (!doc["next"].isNull()) gAudio.nextTrack();
    if (!doc["prev"].isNull()) gAudio.prevTrack();
    if (!doc["stop"].isNull()) gAudio.stop();
    sendJsonOk("音频指令已发送");
  });

  // 自动扫描剩余空闲脚位 (D5/D6/D7 + 硬件串口 RX3/TX1)，探测 DFPlayer Mini 接线与 TF 卡曲目数
  server.on("/api/audio/scan", HTTP_GET, []() {
    static const int8_t pairs[][2] = {
      {14, 13}, {13, 14}, {14, 12}, {12, 14}, {12, 13}, {13, 12}, {3, 1}
    };
    static const char* names[][2] = {
      {"D5","D7"}, {"D7","D5"}, {"D5","D6"}, {"D6","D5"}, {"D6","D7"}, {"D7","D6"}, {"RX","TX"}
    };
    if (gAudio.ss) { delete gAudio.ss; gAudio.ss = nullptr; }
    JsonDocument doc;
    JsonArray found = doc["found"].to<JsonArray>();
    for (size_t k = 0; k < 7; k++) {
      uint8_t rc = 0; uint16_t rp = 0, fc = 0;
      if (DFPlayerLite::probePins(pairs[k][0], pairs[k][1], rc, rp, fc)) {
        JsonObject o = found.add<JsonObject>();
        o["rx"] = pairs[k][0]; o["rxName"] = names[k][0];
        o["tx"] = pairs[k][1]; o["txName"] = names[k][1];
        o["replyCmd"] = rc; o["replyParam"] = rp; o["files"] = fc;
      }
      yield();
    }
    gAudio.begin();
    String out;
    serializeJson(doc, out);
    sendJsonRaw(200, out);
  });

  server.on("/api/notify", HTTP_POST, []() {
    JsonDocument doc;
    deserializeJson(doc, server.arg("plain"));
    const char* txt = doc["text"] | "NOTIFY!";
    uint32_t col = doc["color"] | 0x00FFCCUL;
    uint8_t icon = doc["icon"] | 4;
    uint32_t dur = doc["duration"] | 6000UL;
    triggerNotify(txt, col, icon, dur);
    resetMarquee();
    sendJsonOk("通知已推送");
  });

  // 768 字节 RGB 画面 + 10 字节实时状态尾部，单次请求同步画面、模式、游戏、番茄钟与信号强度
  server.on("/api/frame", HTTP_GET, []() {
    uint8_t pkt[sizeof(gGfx.fb) + 10];
    memcpy(pkt, gGfx.fb, sizeof(gGfx.fb));
    size_t o = sizeof(gGfx.fb);
    pkt[o + 0] = gCfg.mode;
    pkt[o + 1] = gCfg.brightness;
    pkt[o + 2] = gScreenOn ? 1 : 0;
    pkt[o + 3] = gCfg.gameIndex;
    pkt[o + 4] = gCfg.fxIndex;
    pkt[o + 5] = gPomo.running ? 1 : 0;
    pkt[o + 6] = gPomo.isBreak ? 1 : 0;
    uint16_t rem = (gPomo.remainSec > 65535) ? 65535 : (uint16_t)gPomo.remainSec;
    pkt[o + 7] = (uint8_t)(rem >> 8);
    pkt[o + 8] = (uint8_t)(rem & 0xFF);
    int rssiAbs = gApMode ? 0 : constrain(-WiFi.RSSI(), 0, 120);
    pkt[o + 9] = (uint8_t)rssiAbs;
    sendBinaryRam(pkt, sizeof(pkt));
  });

  server.on("/api/canvas", HTTP_GET, []() {
    sendBinaryRam(gCanvas, sizeof(gCanvas));
  });

  server.on("/api/canvas/px", HTTP_POST, []() {
    int x = server.arg("x").toInt();
    int y = server.arg("y").toInt();
    uint32_t rgb = strtoul(server.arg("c").c_str(), nullptr, 16);
    if (x >= 0 && x < MATRIX_W && y >= 0 && y < MATRIX_H) {
      gCanvas[x][y][0] = (rgb >> 16) & 0xFF;
      gCanvas[x][y][1] = (rgb >> 8) & 0xFF;
      gCanvas[x][y][2] = rgb & 0xFF;
      gCfg.mode = MODE_CANVAS;
      gScreenOn = true;
      gBootBannerActive = false;
    }
    server.keepAlive(false);
    server.send(200, "text/plain", "ok");
  });

  // 画板批量写入接口：格式 "x,y,RRGGBB;x,y,RRGGBB;..." 避免拖动涂色拥堵与丢格
  server.on("/api/canvas/batch", HTTP_POST, []() {
    String body = server.arg("plain");
    int start = 0;
    int len = body.length();
    while (start < len) {
      int sep = body.indexOf(';', start);
      if (sep < 0) sep = len;
      int c1 = body.indexOf(',', start);
      int c2 = (c1 > start && c1 < sep) ? body.indexOf(',', c1 + 1) : -1;
      if (c1 > start && c2 > c1 && c2 < sep) {
        int x = body.substring(start, c1).toInt();
        int y = body.substring(c1 + 1, c2).toInt();
        uint32_t rgb = strtoul(body.substring(c2 + 1, sep).c_str(), nullptr, 16);
        if (x >= 0 && x < MATRIX_W && y >= 0 && y < MATRIX_H) {
          gCanvas[x][y][0] = (rgb >> 16) & 0xFF;
          gCanvas[x][y][1] = (rgb >> 8) & 0xFF;
          gCanvas[x][y][2] = rgb & 0xFF;
        }
      }
      start = sep + 1;
    }
    gCfg.mode = MODE_CANVAS;
    gScreenOn = true;
    gBootBannerActive = false;
    sendJsonRaw(200, "{\"ok\":true}");
  });

  // 整屏画板二进制恢复（用于前端一键撤销 Undo）
  server.on("/api/canvas/full", HTTP_POST, []() {
    String body = server.arg("plain");
    if (body.length() == sizeof(gCanvas) * 2) {
      const char* s = body.c_str();
      uint8_t* dst = (uint8_t*)gCanvas;
      auto hexVal = [](char c) -> uint8_t {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return 0;
      };
      for (size_t i = 0; i < sizeof(gCanvas); i++) {
        dst[i] = (hexVal(s[i * 2]) << 4) | hexVal(s[i * 2 + 1]);
      }
      gCfg.mode = MODE_CANVAS;
      gScreenOn = true;
      gBootBannerActive = false;
      sendJsonOk("已撤销");
    } else {
      sendJsonRaw(400, "{\"ok\":false}");
    }
  });

  server.on("/api/rtc/sync", HTTP_POST, []() {
    if (!gRtc.ready) gRtc.autoDetect();
    if (!gRtc.ready) {
      sendJsonRaw(200, "{\"ok\":false,\"msg\":\"未探测到 DS1307/DS3231 模块，请检查 I2C 接线\"}");
      return;
    }
    time_t t = time(nullptr);
    if (t >= 1700000000) {
      struct tm* ti = localtime(&t);
      if (gRtc.writeTime(*ti)) {
        markConfigDirty();
        sendJsonOk("已将当前网络时间写入硬件 RTC 离线时钟!");
        return;
      }
    }
    sendJsonRaw(200, "{\"ok\":false,\"msg\":\"当前尚未获取到网络时间，稍后再试\"}");
  });

  server.on("/api/gpio/stop", HTTP_POST, []() {
    gBtns.begin();
    sendJsonOk();
  });

  server.on("/api/canvas/save", HTTP_POST, []() {
    saveCanvas();
    sendJsonOk("像素画已保存到闪存!");
  });

  server.on("/api/canvas/clear", HTTP_POST, []() {
    memset(gCanvas, 0, sizeof(gCanvas));
    gCfg.mode = MODE_CANVAS;
    sendJsonOk("画板已清空");
  });

  server.on("/api/canvas/preset", HTTP_POST, []() {
    JsonDocument doc;
    deserializeJson(doc, server.arg("plain"));
    loadCanvasPreset((uint8_t)(doc["preset"] | 0));
    gCfg.mode = MODE_CANVAS;
    gBootBannerActive = false;
    sendJsonOk("已加载预设像素画");
  });

  server.on("/api/weather/refresh", HTTP_POST, []() {
    bool ok = fetchWeatherNow();
    JsonDocument doc;
    doc["ok"] = ok;
    doc["valid"] = gWeather.valid;
    doc["temp"] = gWeather.temp;
    doc["hum"] = gWeather.humidity;
    doc["code"] = gWeather.wmoCode;
    doc["isDay"] = gWeather.isDay;
    doc["city"] = gCfg.weatherCity;
    doc["msg"] = ok ? "天气已刷新!" : "天气拉取失败，请检查网络连接";
    String out;
    serializeJson(doc, out);
    sendJsonRaw(200, out);
  });

  // 一键导出配置与像素画板 JSON 备份（默认剔除 Wi-Fi 密码，保护隐私）
  server.on("/api/backup", HTTP_GET, []() {
    JsonDocument doc;
    doc["version"] = 2;
    JsonObject c = doc["config"].to<JsonObject>();
    c["matrixLayout"] = gCfg.matrixLayout;
    c["brightness"] = gCfg.brightness;
    c["mode"] = gCfg.mode;
    c["clockStyle"] = gCfg.clockStyle;
    c["clockShowSec"] = gCfg.clockShowSec;
    c["clockShowDate"] = gCfg.clockShowDate;
    c["clockDateIcon"] = gCfg.clockDateIcon;
    c["tzOffset"] = gCfg.tzOffset;
    c["fxIndex"] = gCfg.fxIndex;
    c["gameIndex"] = gCfg.gameIndex;
    c["pomoFocusMin"] = gCfg.pomoFocusMin;
    c["pomoBreakMin"] = gCfg.pomoBreakMin;
    c["marqueeText"] = gCfg.marqueeText;
    c["marqueeIcon"] = gCfg.marqueeIcon;
    c["marqueeSpeed"] = gCfg.marqueeSpeed;
    c["marqueeColor"] = gCfg.marqueeColor;
    c["btnLeftPin"] = gCfg.btnLeftPin;
    c["btnLeftHigh"] = gCfg.btnLeftHigh;
    c["btnMidPin"] = gCfg.btnMidPin;
    c["btnMidHigh"] = gCfg.btnMidHigh;
    c["btnRightPin"] = gCfg.btnRightPin;
    c["btnRightHigh"] = gCfg.btnRightHigh;
    c["nightEnabled"] = gCfg.nightEnabled;
    c["nightStartH"] = gCfg.nightStartH;
    c["nightStartM"] = gCfg.nightStartM;
    c["nightEndH"] = gCfg.nightEndH;
    c["nightEndM"] = gCfg.nightEndM;
    c["nightAction"] = gCfg.nightAction;
    c["nightBright"] = gCfg.nightBright;
    c["soundEnabled"] = gCfg.soundEnabled;
    c["volume"] = gCfg.volume;
    c["dfRxPin"] = gCfg.dfRxPin;
    c["dfTxPin"] = gCfg.dfTxPin;
    c["carouselEnabled"] = gCfg.carouselEnabled;
    c["carouselMask"] = gCfg.carouselMask;
    c["carouselSec"] = gCfg.carouselSec;
    c["weatherEnabled"] = gCfg.weatherEnabled;
    c["weatherCity"] = gCfg.weatherCity;
    c["weatherLat"] = gCfg.weatherLat;
    c["weatherLon"] = gCfg.weatherLon;

    static const char HEXC[] = "0123456789abcdef";
    String hex;
    hex.reserve(sizeof(gCanvas) * 2);
    const uint8_t* src = (const uint8_t*)gCanvas;
    for (size_t i = 0; i < sizeof(gCanvas); i++) {
      hex += HEXC[src[i] >> 4];
      hex += HEXC[src[i] & 0x0F];
    }
    doc["canvas"] = hex;

    String out;
    serializeJson(doc, out);
    server.keepAlive(false);
    server.sendHeader("Content-Disposition", "attachment; filename=\"pixelbox-backup.json\"");
    server.send(200, "application/json; charset=utf-8", out);
  });

  // 一键导入 JSON 备份恢复（保留当前 Wi-Fi 凭证不被覆盖）
  server.on("/api/restore", HTTP_POST, []() {
    JsonDocument doc;
    if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok) {
      sendJsonRaw(400, "{\"ok\":false,\"msg\":\"备份文件 JSON 格式错误\"}");
      return;
    }
    JsonObject c = doc["config"];
    if (!c.isNull()) {
      if (!c["matrixLayout"].isNull()) gCfg.matrixLayout = ((uint8_t)c["matrixLayout"]) & 0x07;
      if (!c["brightness"].isNull()) gCfg.brightness = (uint8_t)constrain((int)c["brightness"], 5, 180);
      if (!c["mode"].isNull()) gCfg.mode = ((uint8_t)c["mode"]) % MODE_COUNT;
      if (!c["clockStyle"].isNull()) gCfg.clockStyle = (uint8_t)c["clockStyle"];
      if (!c["clockShowSec"].isNull()) gCfg.clockShowSec = (bool)c["clockShowSec"];
      if (!c["clockShowDate"].isNull()) gCfg.clockShowDate = (bool)c["clockShowDate"];
      if (!c["clockDateIcon"].isNull()) gCfg.clockDateIcon = ((uint8_t)c["clockDateIcon"]) % 10;
      if (!c["tzOffset"].isNull()) {
        gCfg.tzOffset = (int8_t)constrain((int)c["tzOffset"], -12, 14);
        configTime((long)gCfg.tzOffset * 3600L, 0, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
      }
      if (!c["fxIndex"].isNull()) gCfg.fxIndex = ((uint8_t)c["fxIndex"]) % 5;
      if (!c["gameIndex"].isNull()) gCfg.gameIndex = ((uint8_t)c["gameIndex"]) % 3;
      if (!c["pomoFocusMin"].isNull()) gCfg.pomoFocusMin = (uint8_t)constrain((int)c["pomoFocusMin"], 1, 99);
      if (!c["pomoBreakMin"].isNull()) gCfg.pomoBreakMin = (uint8_t)constrain((int)c["pomoBreakMin"], 1, 60);
      if (!c["marqueeText"].isNull()) strlcpy(gCfg.marqueeText, c["marqueeText"] | "HELLO PIXELBOX!", sizeof(gCfg.marqueeText));
      if (!c["marqueeIcon"].isNull()) gCfg.marqueeIcon = (uint8_t)c["marqueeIcon"];
      if (!c["marqueeSpeed"].isNull()) gCfg.marqueeSpeed = (uint8_t)constrain((int)c["marqueeSpeed"], 20, 200);
      if (!c["marqueeColor"].isNull()) gCfg.marqueeColor = (uint32_t)c["marqueeColor"];
      if (!c["btnLeftPin"].isNull()) gCfg.btnLeftPin = (int8_t)c["btnLeftPin"];
      if (!c["btnLeftHigh"].isNull()) gCfg.btnLeftHigh = (bool)c["btnLeftHigh"];
      if (!c["btnMidPin"].isNull()) gCfg.btnMidPin = (int8_t)c["btnMidPin"];
      if (!c["btnMidHigh"].isNull()) gCfg.btnMidHigh = (bool)c["btnMidHigh"];
      if (!c["btnRightPin"].isNull()) gCfg.btnRightPin = (int8_t)c["btnRightPin"];
      if (!c["btnRightHigh"].isNull()) gCfg.btnRightHigh = (bool)c["btnRightHigh"];
      if (!c["nightEnabled"].isNull()) gCfg.nightEnabled = (bool)c["nightEnabled"];
      if (!c["nightStartH"].isNull()) gCfg.nightStartH = (uint8_t)constrain((int)c["nightStartH"], 0, 23);
      if (!c["nightStartM"].isNull()) gCfg.nightStartM = (uint8_t)constrain((int)c["nightStartM"], 0, 59);
      if (!c["nightEndH"].isNull()) gCfg.nightEndH = (uint8_t)constrain((int)c["nightEndH"], 0, 23);
      if (!c["nightEndM"].isNull()) gCfg.nightEndM = (uint8_t)constrain((int)c["nightEndM"], 0, 59);
      if (!c["nightAction"].isNull()) gCfg.nightAction = ((uint8_t)c["nightAction"]) & 1;
      if (!c["nightBright"].isNull()) gCfg.nightBright = (uint8_t)constrain((int)c["nightBright"], 5, 40);
      if (!c["soundEnabled"].isNull()) gCfg.soundEnabled = (bool)c["soundEnabled"];
      if (!c["volume"].isNull()) gCfg.volume = (uint8_t)constrain((int)c["volume"], 0, 30);
      if (!c["dfRxPin"].isNull()) gCfg.dfRxPin = (int8_t)c["dfRxPin"];
      if (!c["dfTxPin"].isNull()) gCfg.dfTxPin = (int8_t)c["dfTxPin"];
      if (!c["carouselEnabled"].isNull()) gCfg.carouselEnabled = (bool)c["carouselEnabled"];
      if (!c["carouselMask"].isNull()) gCfg.carouselMask = (uint8_t)c["carouselMask"];
      if (!c["carouselSec"].isNull()) gCfg.carouselSec = (uint16_t)constrain((int)c["carouselSec"], 5, 300);
      if (!c["weatherEnabled"].isNull()) gCfg.weatherEnabled = (bool)c["weatherEnabled"];
      if (!c["weatherCity"].isNull()) strlcpy(gCfg.weatherCity, c["weatherCity"] | "Beijing", sizeof(gCfg.weatherCity));
      if (!c["weatherLat"].isNull()) gCfg.weatherLat = constrain((float)c["weatherLat"], -90.0f, 90.0f);
      if (!c["weatherLon"].isNull()) gCfg.weatherLon = constrain((float)c["weatherLon"], -180.0f, 180.0f);
      gBtns.begin();
      gAudio.begin();
      applyActiveBrightnessNow();
      updateNightSchedule(true);
      gWeather.needFetch = true;
      gLastCarouselMs = millis();
      flushConfigNow();
    }
    const char* hex = doc["canvas"] | "";
    if (strlen(hex) == sizeof(gCanvas) * 2) {
      uint8_t* dst = (uint8_t*)gCanvas;
      auto hexVal = [](char ch) -> uint8_t {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
        if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
        return 0;
      };
      for (size_t i = 0; i < sizeof(gCanvas); i++) {
        dst[i] = (hexVal(hex[i * 2]) << 4) | hexVal(hex[i * 2 + 1]);
      }
      saveCanvas();
    }
    sendJsonOk("备份已恢复并保存!");
  });

  // 安全读取候选 GPIO 电平（避开 LED_PIN=4 和串口 RX/TX），帮助用户一键探测实体按键引脚
  server.on("/api/gpio", HTTP_GET, []() {
    static const uint8_t candGpio[] = {16, 5, 0, 2, 14, 12, 13, 15};
    static const char* candName[] = {"D0", "D1", "D3", "D4", "D5", "D6", "D7", "D8"};
    JsonDocument doc;
    JsonArray arr = doc["pins"].to<JsonArray>();
    for (size_t i = 0; i < 8; i++) {
      uint8_t g = candGpio[i];
      if (gCfg.soundEnabled && (g == gCfg.dfRxPin || g == gCfg.dfTxPin)) continue;
      if (g != 16 && g != 15) pinMode(g, INPUT_PULLUP);
      else pinMode(g, INPUT);
      JsonObject o = arr.add<JsonObject>();
      o["name"] = candName[i];
      o["g"] = g;
      o["v"] = digitalRead(g);
    }
    String out;
    serializeJson(doc, out);
    sendJsonRaw(200, out);
  });

  // 注册 Wi-Fi 无线 OTA 固件升级页面 -> http://<ip>/update
  httpUpdater.setup(&server, "/update");
  server.begin();
}

static void nextMode() {
  gCfg.mode = (gCfg.mode + 1) % MODE_COUNT;
  gBootBannerActive = false;
  gLastCarouselMs = millis();
  if (gCfg.mode == MODE_MARQUEE) resetMarquee();
  if (gCfg.mode == MODE_GAME) gameReset();
  if (gCfg.mode == MODE_WEATHER && !gWeather.valid) gWeather.needFetch = true;
  markConfigDirty();
  gAudio.playTrack(5);
}

static void handleButtons() {
  BtnEvent eL = gBtns.poll(0);
  BtnEvent eM = gBtns.poll(1);
  BtnEvent eR = gBtns.poll(2);

  // 实体组合键：同时按住 左键 + 右键 3 秒，强制开启 PixelBox-Setup 配网热点
  if (gBtns.isPressed(0) && gBtns.isPressed(2)) {
    if (gComboHoldStartMs == 0) {
      gComboHoldStartMs = millis();
    } else if (millis() - gComboHoldStartMs >= 3000) {
      gComboHoldStartMs = 0;
      gComboSuppress = true;
      enterApPortal();
    }
    if (millis() - gComboHoldStartMs >= 300) gComboSuppress = true;
    return;
  } else {
    gComboHoldStartMs = 0;
    if (gComboSuppress) {
      if (!gBtns.isPressed(0) && !gBtns.isPressed(2)) gComboSuppress = false;
      return;
    }
  }

  // 息屏状态下按任意键立即唤醒屏幕（若处于夜间息屏则临时覆盖直到次晚）
  if (!gScreenOn && (eL != BTN_NONE || eM != BTN_NONE || eR != BTN_NONE)) {
    gScreenOn = true;
    if (gInNightWindow) gNightOverride = true;
    applyActiveBrightnessNow();
    return;
  }

  if (eM == BTN_LONG) {
    nextMode();
    return;
  }

  if (eM == BTN_SHORT) {
    if (gCfg.mode == MODE_POMODORO) pomoToggle();
    else if (gCfg.mode == MODE_PET) petPat();
    else if (gCfg.mode == MODE_GAME) {
      if (gGame.gameOver) gameReset();
      else { gCfg.gameIndex = (gCfg.gameIndex + 1) % 3; gameReset(); }
    } else {
      nextMode();
    }
  }

  if (eL == BTN_SHORT || eR == BTN_SHORT) {
    bool isLeft = (eL == BTN_SHORT);
    switch (gCfg.mode) {
      case MODE_CLOCK:
        if (isLeft) gCfg.clockStyle = (gCfg.clockStyle + 1) % 4;
        else gCfg.clockShowSec = !gCfg.clockShowSec;
        markConfigDirty();
        break;
      case MODE_PET:
        if (isLeft) petFeed();
        else petPat();
        break;
      case MODE_FX:
        gCfg.fxIndex = (gCfg.fxIndex + 5 + (isLeft ? -1 : 1)) % 5;
        markConfigDirty();
        break;
      case MODE_POMODORO:
        if (isLeft) pomoToggle();
        else pomoReset(!gPomo.isBreak);
        break;
      case MODE_MARQUEE:
        gGfx.setBrightness(constrain((int)gCfg.brightness + (isLeft ? -15 : 15), 10, 160));
        gSoftBright = gCfg.brightness;
        gSoftRampDone = true;
        markConfigDirty();
        break;
      case MODE_CANVAS:
        gCanvasPresetIdx = (gCanvasPresetIdx + 4 + (isLeft ? -1 : 1)) % 4;
        loadCanvasPreset(gCanvasPresetIdx);
        break;
      case MODE_GAME:
        gameInput(isLeft ? GIN_LEFT : GIN_RIGHT);
        break;
      case MODE_WEATHER:
        if (isLeft) gWeather.showHumUntilMs = (gWeather.showHumUntilMs > millis()) ? 0 : (millis() + 4500);
        else gWeather.needFetch = true;
        break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(80);
  randomSeed(ESP.getCycleCount());

  LittleFS.begin();
  loadConfig();
  loadCanvas();

  // 先设定时区与 SNTP 同步回调，再读取 DS1307 / DS3231 硬件时钟（彻底离线开机也能精准走时）
  configTime((long)gCfg.tzOffset * 3600L, 0, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
  settimeofday_cb([](bool from_sntp) {
    if (from_sntp) gNeedSyncRtc = true;
  });

  gGfx.begin();
  // 上电限流软启动：联网阶段将亮度限制在安全低值，避免 5V 电源瞬间浪涌压降
  gSoftBright = (gCfg.brightness > 25) ? 25 : gCfg.brightness;
  gGfx.strip.setBrightness(gSoftBright);
  gSoftRampDone = (gSoftBright >= gCfg.brightness);

  gBtns.begin();
  gAudio.begin();
  if (gRtc.autoDetect()) {
    gRtc.seedSystemClock();
    markConfigDirty();
  }
  pomoReset(false);
  gameReset();

  connectWiFi();
  updateNightSchedule(true);
  setupRoutes();
}

void loop() {
  if (gApMode) dnsServer.processNextRequest();
  else if (gMdnsStarted) MDNS.update();
  server.handleClient();

  if (gNeedSyncRtc) {
    gNeedSyncRtc = false;
    if (gRtc.ready) {
      time_t t = time(nullptr);
      if (t >= 1700000000) {
        struct tm* ti = localtime(&t);
        gRtc.writeTime(*ti);
      }
    }
  }

  updateNightSchedule(false);
  updateCarousel(millis());

  // 后台非阻塞定时刷新天气（连网 5 秒后首次拉取，之后每 15 分钟刷新一次，游戏进行时不打断）
  if (gCfg.weatherEnabled && !gApMode && WiFi.status() == WL_CONNECTED &&
      !(gCfg.mode == MODE_GAME && !gGame.gameOver)) {
    uint32_t nowW = millis();
    bool dueFirst = gWeather.needFetch && (gBootConnectedMs == 0 || nowW - gBootConnectedMs > 5000);
    bool duePeriodic = gWeather.valid && (nowW - gWeather.lastFetchMs >= 900000UL);
    bool dueRetry = !gWeather.valid && gWeather.lastFetchMs > 0 && (nowW - gWeather.lastFetchMs >= 60000UL);
    if (dueFirst || duePeriodic || dueRetry) {
      gWeather.needFetch = false;
      gWeather.lastFetchMs = nowW;
      fetchWeatherNow();
    }
  }

  if (gPendingRebootMs > 0 && millis() >= gPendingRebootMs) {
    if (gCfgDirty) flushConfigNow();
    ESP.restart();
  }
  if (gPendingApMs > 0 && millis() >= gPendingApMs) {
    gPendingApMs = 0;
    enterApPortal();
  }
  // 3 秒防抖延迟落盘：避免操作瞬间阻塞接口，大幅降低断电撞写盘概率并延长 Flash 寿命
  if (gCfgDirty && (millis() - gCfgDirtyMs >= 3000)) {
    flushConfigNow();
  }

  handleButtons();

  uint32_t now = millis();
  if (now - gLastFrameMs >= 33) { // ~30 FPS 流畅渲染
    gLastFrameMs = now;

    // 联网完成后平滑渐亮到目标亮度（尊重夜间微光亮度）
    if (!gSoftRampDone) {
      uint8_t tb = targetActiveBrightness();
      if (gSoftBright + 3 < tb) gSoftBright += 3;
      else { gSoftBright = tb; gSoftRampDone = true; }
      gGfx.strip.setBrightness(gSoftBright);
      gGfx.dirtyForce = true;
    }

    // 长按组合键进配网热点时，在屏幕上实时画 3 秒进度条反馈
    if (gComboHoldStartMs > 0 && now - gComboHoldStartMs >= 300) {
      uint32_t elapsed = now - gComboHoldStartMs;
      int bar = constrain((int)(elapsed * 22 / 3000), 1, 22);
      gGfx.clear();
      gGfx.drawIcon(10, 0, 0);
      gGfx.drawText3x5(10, 1, "AP...", 0, 235, 255);
      gGfx.fillRect(10, 7, bar, 1, 255, 190, 30);
      gGfx.show();
      return;
    }

    if (!gScreenOn) {
      gGfx.clear();
      gGfx.show();
      return;
    }

    if (gNotify.active) {
      if (now - gNotify.startMs >= gNotify.durationMs) {
        gNotify.active = false;
      } else {
        renderMarqueeText(now, gNotify.text, gNotify.icon, gNotify.color, 55);
      }
    } else if (gBootBannerActive) {
      if (now >= gBootBannerEndMs) {
        gBootBannerActive = false;
      } else {
        renderMarqueeText(now, gBootBannerText, 10, 0x00E5FF, 55);
      }
    } else {
      switch (gCfg.mode) {
        case MODE_CLOCK:     renderClock(now); break;
        case MODE_PET:       renderPet(now); break;
        case MODE_FX:        renderFX(now); break;
        case MODE_POMODORO:  renderPomodoro(now); break;
        case MODE_MARQUEE:   renderMarqueeText(now, gCfg.marqueeText, gCfg.marqueeIcon, gCfg.marqueeColor, gCfg.marqueeSpeed); break;
        case MODE_CANVAS:    renderCanvas(); break;
        case MODE_GAME:      renderGame(now); break;
        case MODE_WEATHER:   renderWeather(now); break;
      }
    }
    gGfx.show();
    server.handleClient();
  }
}
