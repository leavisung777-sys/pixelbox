#pragma once
#include <Arduino.h>

// PixelBox WebUI 2.0：全中文、模式即面板、串行无拥堵同步、批量手绘画板、低延迟游戏手柄（存 Flash PROGMEM）
static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="referrer" content="no-referrer">
<meta name="theme-color" content="#090d16">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="PixelBox">
<link rel="manifest" href="/manifest.webmanifest">
<link rel="icon" type="image/svg+xml" href="/icon.svg">
<link rel="apple-touch-icon" href="/icon.svg">
<title>PixelBox 极客像素盒</title>
<style>
:root{--bg:#090d16;--card:#131b2e;--card2:#1a2540;--bd:#253456;--acc:#00e5ff;--acc2:#a855f7;--txt:#f1f5f9;--sub:#94a3b8;--ok:#22c55e;--warn:#f59e0b;--err:#ef4444}
*{box-sizing:border-box;margin:0;padding:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI","PingFang SC","Microsoft YaHei",sans-serif;-webkit-tap-highlight-color:transparent}
body{background:radial-gradient(circle at 85% 0%,#1a2342,var(--bg) 52%);color:var(--txt);min-height:100vh;padding:10px 10px 64px}
.wrap{max-width:740px;margin:0 auto}
header{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px;padding:10px 13px;background:var(--card);border:1px solid var(--bd);border-radius:14px}
.brand{font-weight:800;font-size:17px;letter-spacing:.3px;background:linear-gradient(90deg,var(--acc),var(--acc2));-webkit-background-clip:text;-webkit-text-fill-color:transparent}
.hright{display:flex;align-items:center;gap:7px}
.pill{font-size:12px;padding:4px 10px;border-radius:99px;border:1px solid #2d3e66;background:var(--card2);color:var(--txt);cursor:pointer;font-weight:600}
.pill.ok{background:#0f2b22;color:#86efac;border-color:#1f6448;cursor:default}
.pill.err{background:#2d1218;color:#fca5a5;border-color:#7f1d1d;cursor:default}
.pill.off{background:#1f2937;color:#9ca3af;border-color:#4b5563}
.preview{background:#05070e;border:1.5px solid var(--bd);border-radius:14px;padding:9px;margin-bottom:10px;box-shadow:0 8px 26px rgba(0,229,255,.07)}
.pbar{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px;font-size:12px;color:var(--sub)}
#liveCanvas{width:100%;height:auto;display:block;border-radius:6px;background:#080b13}
.tabs{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-bottom:10px}
.tab{padding:9px;text-align:center;background:var(--card);border:1px solid var(--bd);border-radius:11px;color:var(--sub);font-size:14px;font-weight:700;cursor:pointer;transition:.15s}
.tab.active{background:linear-gradient(135deg,#0284c7,#7c3aed);color:#fff;border-color:transparent}
.page{display:none}.page.active{display:block}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:13px;margin-bottom:10px}
.card h3{font-size:14px;color:var(--acc);margin-bottom:10px;display:flex;justify-content:space-between;align-items:center;gap:8px}
.modes{display:grid;grid-template-columns:repeat(4,1fr);gap:7px}
@media(max-width:520px){.modes{grid-template-columns:repeat(2,1fr)}}
.mbtn{padding:10px 6px;border-radius:11px;background:var(--card2);border:1px solid #2b3c64;color:var(--txt);font-size:13px;font-weight:600;cursor:pointer;text-align:center;transition:.12s}
.mbtn.on{background:linear-gradient(135deg,rgba(0,229,255,.22),rgba(168,85,247,.3));border-color:var(--acc);box-shadow:0 0 12px rgba(0,229,255,.25)}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-bottom:9px}
.row:last-child{margin-bottom:0}
label{font-size:13px;color:var(--sub);display:inline-flex;align-items:center;gap:4px}
input[type=text],input[type=password],input[type=number],input[type=time],select{background:#0b1120;border:1px solid #2c3d66;color:var(--txt);padding:7px 10px;border-radius:8px;font-size:13px;outline:none;flex:1;min-width:76px}
input:disabled{opacity:.4;cursor:not-allowed}
input[type=range]{flex:1;accent-color:var(--acc)}
input[type=color]{width:36px;height:32px;border:none;background:none;cursor:pointer;padding:0}
.btn{padding:8px 13px;border:none;border-radius:9px;background:linear-gradient(135deg,#0284c7,#7c3aed);color:#fff;font-size:13px;font-weight:600;cursor:pointer;transition:.1s;user-select:none}
.btn:active{transform:scale(.95)}
.btn.sec{background:var(--card2);border:1px solid #334672;color:var(--txt)}
.btn.sec.on{background:linear-gradient(135deg,rgba(0,229,255,.22),rgba(168,85,247,.28));border-color:var(--acc);color:#fff}
.btn.ok{background:linear-gradient(135deg,#16a34a,#059669)}
.btn.warn{background:linear-gradient(135deg,#d97706,#ea580c)}
.btn.danger{background:linear-gradient(135deg,#dc2626,#be123c)}
.subpanel{display:none}.subpanel.show{display:block}
.big-clock{font-size:28px;font-weight:800;letter-spacing:2px;color:#fff;font-variant-numeric:tabular-nums}
.dpad{display:grid;grid-template-columns:repeat(3,68px);grid-template-rows:repeat(2,56px);gap:9px;justify-content:center;margin:10px 0 6px}
.dpad button{font-size:22px;border-radius:13px;border:1px solid #3d5284;background:var(--card2);color:#fff;cursor:pointer;user-select:none;touch-action:none}
.dpad button:active{background:var(--acc);color:#000}
.swatches{display:flex;gap:5px;flex-wrap:wrap;align-items:center}
.sw{width:24px;height:24px;border-radius:6px;border:2px solid transparent;cursor:pointer}
.sw.on{border-color:#fff;transform:scale(1.12)}
#paintGrid{display:grid;grid-template-columns:repeat(32,1fr);gap:1px;background:#1e293b;padding:4px;border-radius:9px;touch-action:none;user-select:none;margin-top:8px}
.px{aspect-ratio:1;background:#080c14;border-radius:2px;cursor:crosshair}
.gpio-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
.gchip{padding:7px;border-radius:8px;background:#0d1425;border:1px solid #273558;font-size:12px;text-align:center}
.gchip.hi{border-color:var(--ok);background:#102a22;color:#86efac}
.gchip.lo{border-color:#64748b;color:#cbd5e1}
.wlist{display:flex;flex-direction:column;gap:6px;margin-bottom:9px}
.witem{display:flex;justify-content:space-between;align-items:center;padding:8px 11px;border-radius:9px;background:#0b1120;border:1px solid #293a60;cursor:pointer;font-size:13px}
.witem:hover{border-color:var(--acc);background:#121d36}
.ap-tip{display:none;background:#2b1f08;border:1px solid var(--warn);color:#fde68a;padding:9px 12px;border-radius:11px;font-size:13px;margin-bottom:10px;cursor:pointer;text-align:center;font-weight:600}
.hint{font-size:12px;color:var(--sub);line-height:1.5}
.toast{position:fixed;bottom:16px;left:50%;transform:translateX(-50%);background:#0f172a;border:1px solid var(--acc);color:#fff;padding:8px 16px;border-radius:99px;font-size:13px;display:none;z-index:99;box-shadow:0 4px 20px rgba(0,0,0,.55)}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">⚡ PixelBox</div>
    <div class="hright">
      <button class="pill" id="pwrBtn" onclick="toggleScreen()">🌙 息屏</button>
      <span class="pill ok" id="statusBadge">在线</span>
    </div>
  </header>

  <div class="preview">
    <div class="pbar">
      <span id="liveModeName">实时屏幕同步</span>
      <span style="display:flex;gap:8px;align-items:center">
        <label style="font-size:11px"><input type="checkbox" id="fastPreview" onchange="updatePreviewRate()"> 高帧预览</label>
        <span id="ipLabel"></span>
      </span>
    </div>
    <canvas id="liveCanvas" width="320" height="80"></canvas>
  </div>

  <div id="apBanner" class="ap-tip" onclick="openPage('sys',document.querySelectorAll('.tab')[1]);scanWifi()">📡 当前处于配网热点模式 — 点这里扫描并连接 2.4GHz Wi-Fi →</div>

  <div class="tabs">
    <div class="tab active" onclick="openPage('main',this)">🎛️ 主控面板</div>
    <div class="tab" onclick="openPage('sys',this)">⚙️ 硬件与系统</div>
  </div>

  <!-- 主控面板 -->
  <div id="page-main" class="page active">
    <div class="card">
      <div class="row" style="margin-bottom:10px">
        <label>☀️ 亮度</label>
        <input type="range" id="bright" min="5" max="160" value="55" oninput="$('briVal').textContent=this.value" onchange="api('/api/set',{brightness:+this.value})">
        <span id="briVal" style="width:30px;text-align:right;font-weight:700">55</span>
      </div>
      <div class="modes" id="modeBtns">
        <button class="mbtn" data-m="0" onclick="setMode(0)">⏰ 炫彩时钟</button>
        <button class="mbtn" data-m="1" onclick="setMode(1)">🐱 赛博宠物</button>
        <button class="mbtn" data-m="2" onclick="setMode(2)">✨ 炫酷动效</button>
        <button class="mbtn" data-m="3" onclick="setMode(3)">🍅 番茄钟</button>
        <button class="mbtn" data-m="4" onclick="setMode(4)">💬 滚动弹幕</button>
        <button class="mbtn" data-m="5" onclick="setMode(5)">🎨 手绘画板</button>
        <button class="mbtn" data-m="6" onclick="setMode(6)">👾 复古游戏</button>
        <button class="mbtn" data-m="7" onclick="setMode(7)">🌤️ 实时天气</button>
      </div>
    </div>

    <!-- 模式 0: 时钟专属 -->
    <div id="sub-0" class="card subpanel">
      <h3>⏰ 时钟个性化设置</h3>
      <div class="row">
        <label>配色风格</label>
        <select id="clockStyle" onchange="api('/api/set',{clockStyle:+this.value,mode:0})">
          <option value="0">赛博彩虹渐变</option>
          <option value="1">青色未来</option>
          <option value="2">复古琥珀金</option>
          <option value="3">极简纯白</option>
        </select>
        <label>日期图标</label>
        <select id="clockDateIcon" onchange="api('/api/set',{clockDateIcon:+this.value,mode:0})">
          <option value="1">❤️ 爱心</option>
          <option value="6">🐱 小猫</option>
          <option value="2">🚀 火箭</option>
          <option value="5">🔥 火焰</option>
          <option value="4">⚡ 闪电</option>
          <option value="3">🎵 音符</option>
          <option value="7">🏆 奖杯</option>
          <option value="8">☁️ 云朵</option>
          <option value="9">🍅 番茄</option>
          <option value="0">无图标</option>
        </select>
      </div>
      <div class="row">
        <label><input type="checkbox" id="clockSec" onchange="api('/api/set',{clockShowSec:this.checked,mode:0})"> 显示秒数 (HH:MM:SS)</label>
        <label><input type="checkbox" id="clockDate" onchange="api('/api/set',{clockShowDate:this.checked,mode:0})"> 定时轮播日期</label>
      </div>
    </div>

    <!-- 模式 1: 宠物专属 -->
    <div id="sub-1" class="card subpanel">
      <h3>🐱 赛博像素猫互动</h3>
      <div class="row">
        <button class="btn ok" onclick="api('/api/pet',{act:'feed'})">🐟 投喂小鱼干</button>
        <button class="btn" onclick="api('/api/pet',{act:'pat'})">💕 摸摸头蹭蹭</button>
      </div>
      <div class="hint">机身实体按键也可以直接互动：左键喂鱼、中键/右键摸头。</div>
    </div>

    <!-- 模式 2: 动效专属 -->
    <div id="sub-2" class="card subpanel">
      <h3>✨ 桌搭炫酷动效</h3>
      <div class="row" id="fxBtns">
        <button class="btn sec" data-fx="0" onclick="setFx(0)">🟢 代码雨</button>
        <button class="btn sec" data-fx="1" onclick="setFx(1)">🔥 赛博火焰</button>
        <button class="btn sec" data-fx="2" onclick="setFx(2)">🌈 彩虹极光</button>
        <button class="btn sec" data-fx="3" onclick="setFx(3)">🌠 星空流星</button>
        <button class="btn sec" data-fx="4" onclick="setFx(4)">🎵 16段频谱</button>
      </div>
    </div>

    <!-- 模式 3: 番茄钟专属 -->
    <div id="sub-3" class="card subpanel">
      <h3>🍅 像素番茄钟 <span id="pomoStatus" class="hint"></span></h3>
      <div class="row" style="justify-content:space-between">
        <div class="big-clock" id="pomoClock">25:00</div>
        <div class="row" style="margin:0">
          <button class="btn sec" onclick="pomoPreset(1,1)">1分</button>
          <button class="btn sec" onclick="pomoPreset(15,5)">15分</button>
          <button class="btn sec" onclick="pomoPreset(25,5)">25分</button>
          <button class="btn sec" onclick="pomoPreset(45,10)">45分</button>
        </div>
      </div>
      <div class="row">
        <label>专注(分)</label><input type="number" id="pFocus" value="25" min="1" max="99" style="max-width:74px">
        <label>休息(分)</label><input type="number" id="pBreak" value="5" min="1" max="60" style="max-width:74px">
      </div>
      <div class="row">
        <button class="btn" onclick="pomoCmd('start')">▶ 应用并开始</button>
        <button class="btn sec" onclick="pomoCmd('toggle')">⏯ 暂停/继续</button>
        <button class="btn sec" onclick="pomoCmd('reset')">↺ 重置</button>
        <button class="btn ok" onclick="pomoCmd('break')">☕ 开始休息</button>
      </div>
    </div>

    <!-- 模式 4: 弹幕专属 -->
    <div id="sub-4" class="card subpanel">
      <h3>💬 自定义滚动弹幕 / 临时弹窗通知</h3>
      <div class="row">
        <input type="text" id="mText" placeholder="仅支持英文/数字/符号，如 HELLO PIXELBOX!" oninput="checkAscii(this)">
        <select id="mIcon" style="max-width:112px">
          <option value="0">无图标</option><option value="1">❤️ 爱心</option><option value="2">🚀 火箭</option>
          <option value="3">🎵 音符</option><option value="4">⚡ 闪电</option><option value="5">🔥 火焰</option>
          <option value="6">🐱 小猫</option><option value="7">🏆 奖杯</option><option value="8">☁️ 云朵</option>
        </select>
      </div>
      <div id="asciiWarn" class="hint" style="color:var(--warn);display:none;margin-bottom:6px">⚠️ 8×32 点阵字库暂不支持中文字符，中文会被跳过，请使用英文/数字/符号（或切到「手绘画板」自由绘制）。</div>
      <div class="row">
        <label><input type="checkbox" id="mRainbow" checked onchange="$('mColor').disabled=this.checked"> 彩虹字</label>
        <input type="color" id="mColor" value="#00ffcc" disabled>
        <label>速度(慢→快)</label>
        <input type="range" id="mSpeed" min="1" max="10" value="6">
      </div>
      <div class="row">
        <button class="btn" onclick="sendMarquee()">应用常驻弹幕</button>
        <button class="btn warn" onclick="sendNotify()">弹出 6 秒通知</button>
      </div>
    </div>

    <!-- 模式 5: 手绘画板专属 -->
    <div id="sub-5" class="card subpanel">
      <h3>🎨 8×32 自由像素画板 <span class="hint">支持鼠标/手指拖动涂色</span></h3>
      <div class="row">
        <div class="swatches" id="swatches"></div>
        <input type="color" id="brushColor" value="#00e5ff" onchange="pickColor(this.value)">
      </div>
      <div class="row">
        <button class="btn sec on" id="toolPen" onclick="setTool('pen')">✏️ 画笔</button>
        <button class="btn sec" id="toolFill" onclick="setTool('fill')">🪣 填色桶</button>
        <button class="btn sec" id="toolErase" onclick="setTool('erase')">🧽 橡皮擦</button>
        <button class="btn sec" onclick="undoCanvas()">↩ 撤销</button>
        <button class="btn ok" onclick="saveCanvas()">💾 保存</button>
        <button class="btn danger" onclick="clearCanvas()">清空</button>
      </div>
      <div class="row">
        <label>模板:</label>
        <button class="btn sec" onclick="loadPreset(0)">小猫爱心</button>
        <button class="btn sec" onclick="loadPreset(1)">霓虹幽灵</button>
        <button class="btn sec" onclick="loadPreset(2)">赛博日落</button>
        <button class="btn sec" onclick="loadPreset(3)">太空火箭</button>
      </div>
      <div id="paintGrid"></div>
    </div>

    <!-- 模式 6: 复古游戏专属 -->
    <div id="sub-6" class="card subpanel">
      <h3>👾 复古 8-bit 游戏机 <span class="hint">键盘 WASD / 方向键直控</span></h3>
      <div class="row" id="gameBtns">
        <button class="btn sec" data-g="0" onclick="startGame(0)">🐍 贪吃蛇</button>
        <button class="btn sec" data-g="1" onclick="startGame(1)">🦖 恐龙跑酷</button>
        <button class="btn sec" data-g="2" onclick="startGame(2)">🧱 打砖块</button>
        <button class="btn danger" onclick="api('/api/game',{act:'reset'})">↺ 重开</button>
      </div>
      <div class="dpad">
        <div></div>
        <button onpointerdown="holdDir(event,'up')" onpointerup="stopHold()" onpointerleave="stopHold()" onpointercancel="stopHold()">▲</button>
        <div></div>
        <button onpointerdown="holdDir(event,'left')" onpointerup="stopHold()" onpointerleave="stopHold()" onpointercancel="stopHold()">◀</button>
        <button onpointerdown="holdDir(event,'down')" onpointerup="stopHold()" onpointerleave="stopHold()" onpointercancel="stopHold()">▼</button>
        <button onpointerdown="holdDir(event,'right')" onpointerup="stopHold()" onpointerleave="stopHold()" onpointercancel="stopHold()">▶</button>
      </div>
      <div class="hint" style="text-align:center">已开启低延迟触控与按住连发；也可直接用实体左/右键玩，中键切换游戏。</div>
    </div>

    <!-- 模式 7: 实时天气专属 -->
    <div id="sub-7" class="card subpanel">
      <h3>🌤️ 实时天气（支持精确到区/县）
        <button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="refreshWeather()">🔄 立即刷新</button>
      </h3>
      <div class="row" style="background:#0b1120;border:1px solid #243356;border-radius:10px;padding:9px 11px;justify-content:space-between">
        <span id="wSummary" style="font-size:14px;font-weight:700;color:#e2e8f0">正在等待天气同步...</span>
        <span class="hint">每 15 分钟自动更新</span>
      </div>
      <div class="row">
        <label style="white-space:nowrap">🇨🇳 省市区</label>
        <select id="cnProv" onfocus="loadCnProvinces()" onchange="onCnProvChange(this.value)"><option value="">选择省份...</option></select>
        <select id="cnCity" onchange="onCnCityChange(this.value)" disabled><option value="">市 / 直辖区...</option></select>
        <select id="cnDist" onchange="onCnDistChange(this.value)" disabled><option value="">区 / 县...</option></select>
      </div>
      <div class="row">
        <input type="text" id="wSearch" placeholder="或直接搜区县/海外城市（如 海淀区 / 南京江宁 / Tokyo）" onkeydown="if(event.key==='Enter')searchCity()">
        <button class="btn sec" onclick="searchCity()">🔍 搜索</button>
      </div>
      <div id="cityList" class="wlist"></div>
      <div class="row">
        <label>位置</label><input type="text" id="wCity" value="北京市·海淀区" style="min-width:110px">
        <label>纬度</label><input type="number" id="wLat" step="0.0001" value="39.9593" style="max-width:96px">
        <label>经度</label><input type="number" id="wLon" step="0.0001" value="116.2981" style="max-width:96px">
        <button class="btn ok" onclick="saveWeather()">应用并刷新</button>
      </div>
      <div class="hint">白天/夜晚自动切换太阳与弯月动画；屏幕轮换显示「温度」与「💧 湿度」，左键可秒切、右键立即刷新。</div>
    </div>

    <!-- 多模式自动轮播 -->
    <div class="card">
      <h3>🔁 多模式自动轮播
        <label style="font-size:12px;color:var(--txt)"><input type="checkbox" id="cEn" onchange="saveCarousel()"> 开启轮播</label>
      </h3>
      <div class="row">
        <label><input type="checkbox" id="cM0" onchange="saveCarousel()"> 时钟</label>
        <label><input type="checkbox" id="cM1" onchange="saveCarousel()"> 宠物</label>
        <label><input type="checkbox" id="cM2" onchange="saveCarousel()"> 动效</label>
        <label><input type="checkbox" id="cM7" onchange="saveCarousel()"> 天气</label>
        <label><input type="checkbox" id="cM4" onchange="saveCarousel()"> 弹幕</label>
        <label><input type="checkbox" id="cM5" onchange="saveCarousel()"> 画板</label>
      </div>
      <div class="row">
        <label>每页停留(秒)</label>
        <input type="range" id="cSec" min="5" max="120" value="15" oninput="$('cSecVal').textContent=this.value+'s'" onchange="saveCarousel()">
        <span id="cSecVal" style="width:38px;text-align:right;font-weight:700">15s</span>
      </div>
      <div class="hint">番茄钟计时中或玩小游戏时会自动暂停轮播，绝不打断你的专注或操作。</div>
    </div>
  </div>

  <!-- 硬件与系统 -->
  <div id="page-sys" class="page">
    <div class="card">
      <h3>🌙 夜间定时自动调暗 / 息屏
        <label style="font-size:12px;color:var(--txt)"><input type="checkbox" id="nEn" onchange="saveNight()"> 开启定时</label>
      </h3>
      <div class="row">
        <label>开始</label><input type="time" id="nStart" value="23:00" onchange="saveNight()">
        <label>结束</label><input type="time" id="nEnd" value="07:30" onchange="saveNight()">
        <select id="nAct" onchange="saveNight()">
          <option value="0">自动降为微光</option>
          <option value="1">自动息屏</option>
        </select>
      </div>
      <div class="row">
        <label>微光亮度</label>
        <input type="range" id="nBri" min="5" max="40" value="8" oninput="$('nBriVal').textContent=this.value" onchange="saveNight()">
        <span id="nBriVal" style="width:26px;text-align:right;font-weight:700">8</span>
        <button class="btn ok" onclick="saveNight(true)">保存</button>
      </div>
      <div class="hint">跨午夜自动生效（如 23:00 → 07:30），早晨自动恢复白天亮度；夜间手动按实体键或点亮屏可临时唤醒，不抢控制权。</div>
    </div>

    <div class="card">
      <h3>🕐 离线硬件时钟 & 🌍 时区 / 固定域名</h3>
      <div class="row" style="justify-content:space-between">
        <span id="rtcInfo" class="hint">正在检测硬件 RTC 模块...</span>
        <button class="btn sec" onclick="syncRtc()">🔄 立即校准写入</button>
      </div>
      <div class="row">
        <label>时区 (UTC)</label>
        <select id="tzOff" onchange="api('/api/set',{tzOffset:+this.value,save:true})">
          <option value="-8">UTC-8 (洛杉矶)</option><option value="-5">UTC-5 (纽约)</option>
          <option value="0">UTC+0 (伦敦)</option><option value="1">UTC+1 (柏林/巴黎)</option>
          <option value="7">UTC+7 (曼谷)</option><option value="8" selected>UTC+8 (北京/上海/台北)</option>
          <option value="9">UTC+9 (东京/首尔)</option><option value="10">UTC+10 (悉尼)</option>
        </select>
      </div>
      <div class="hint">局域网固定访问地址：<b><a href="http://pixelbox.local" style="color:var(--acc);text-decoration:none">http://pixelbox.local</a></b>（即使路由器重新分配了 IP 也能直接访问）。</div>
    </div>

    <div class="card">
      <h3>💾 配置与像素画板备份 / 恢复</h3>
      <div class="row">
        <a href="/api/backup" download="pixelbox-backup.json" class="btn ok" style="text-decoration:none">📥 导出 JSON 备份</a>
        <button class="btn sec" onclick="$('restoreFile').click()">📤 导入备份恢复</button>
        <input type="file" id="restoreFile" accept=".json,application/json" style="display:none" onchange="importBackup(this)">
      </div>
      <div class="hint">导出包含全部模式设置与当前 8×32 手绘画板（自动剔除 Wi-Fi 密码保证安全）。📱 手机浏览器点「添加到主屏幕」可获得 PixelBox 专属桌面图标与全屏体验。</div>
    </div>

    <div class="card">
      <h3>📐 屏幕方向校准</h3>
      <div class="row">
        <select id="matrixLayout" onchange="api('/api/set',{matrixLayout:+this.value})">
          <option value="0">布局 0: 列蛇形 (标准默认)</option>
          <option value="1">布局 1: 列蛇形反向</option>
          <option value="2">布局 2: 列逐行</option>
          <option value="3">布局 3: 行蛇形</option>
          <option value="4">布局 4: 列蛇形 + 旋转180°</option>
          <option value="5">布局 5: 列蛇形反向 + 旋转180°</option>
          <option value="6">布局 6: 列逐行 + 旋转180°</option>
          <option value="7">布局 7: 行蛇形 + 旋转180°</option>
        </select>
        <button class="btn ok" onclick="api('/api/save',{})">保存配置</button>
      </div>
    </div>

    <div class="card">
      <h3>🔘 实体按键检测与绑定</h3>
      <div class="row">
        <button class="btn sec" id="gpioPollBtn" onclick="toggleGpioPoll()">🔍 开启实时电平检测</button>
      </div>
      <div class="gpio-grid" id="gpioGrid" style="margin-bottom:10px"></div>
      <div class="row">
        <label>左键</label><input type="number" id="bL" style="max-width:60px"><label><input type="checkbox" id="bLH">高触发</label>
        <label>中键</label><input type="number" id="bM" style="max-width:60px"><label><input type="checkbox" id="bMH">高触发</label>
        <label>右键</label><input type="number" id="bR" style="max-width:60px"><label><input type="checkbox" id="bRH">高触发</label>
      </div>
      <div class="row">
        <button class="btn ok" onclick="saveButtons()">保存按键绑定</button>
        <span class="hint">D0=16 D1=5 D3=0 D4=2 D5=14 D6=12 D7=13 D8=15</span>
      </div>
    </div>

    <div class="card">
      <h3>🔊 DFPlayer Mini 语音与音效（可选）</h3>
      <div class="row">
        <label><input type="checkbox" id="sndEn"> 启用串口音效</label>
        <label>音量</label><input type="range" id="sndVol" min="0" max="30" value="18" onchange="api('/api/audio',{vol:+this.value})">
      </div>
      <div class="row">
        <button class="btn sec" onclick="api('/api/audio',{play:1,mp3:true})">🎵 曲目 1</button>
        <button class="btn sec" onclick="api('/api/audio',{play:2,mp3:true})">🎵 曲目 2</button>
        <button class="btn sec" onclick="api('/api/audio',{play:5,mp3:true})">🔔 提示音</button>
        <button class="btn sec" onclick="api('/api/audio',{play:6,mp3:true})">🍅 番茄完成</button>
        <button class="btn sec" onclick="api('/api/audio',{play:9,mp3:true})">🐱 宠物互动</button>
      </div>
      <div class="row">
        <button class="btn sec" onclick="api('/api/audio',{prev:1})">⏮ 上一首</button>
        <button class="btn sec" onclick="api('/api/audio',{next:1})">⏭ 下一首</button>
        <button class="btn danger" onclick="api('/api/audio',{stop:1})">⏹ 停止</button>
      </div>
      <div class="row">
        <label>RX(GPIO)</label><input type="number" id="dfRx" value="13" style="max-width:68px">
        <label>TX(GPIO)</label><input type="number" id="dfTx" value="14" style="max-width:68px">
        <button class="btn ok" onclick="saveAudio()">保存音频设置</button>
      </div>
    </div>

    <div class="card">
      <h3>📡 Wi-Fi 网络切换与 🚀 无线 OTA 升级</h3>
      <div class="row">
        <button class="btn sec" id="scanWifiBtn" onclick="scanWifi()">🔍 扫描附近 2.4G Wi-Fi</button>
        <button class="btn warn" onclick="if(confirm('立即断开当前网络并开启 PixelBox-Setup 配网热点？'))api('/api/wifi/ap',{})">📡 开启配网热点</button>
      </div>
      <div id="wifiList" class="wlist"></div>
      <div class="row">
        <input type="text" id="wSsid" placeholder="2.4GHz Wi-Fi 名称（可点上方扫描选择）">
        <input type="password" id="wPass" placeholder="Wi-Fi 密码（留空保持不变）">
        <button class="btn ok" onclick="saveWifi()">保存并重连</button>
      </div>
      <div class="hint" style="margin-bottom:10px">💡 断网救砖技巧：随时<b>同时按住 左键 + 右键 3 秒</b>，屏幕出现 AP 进度条后即可强制开启 <b>PixelBox-Setup</b> 热点（访问 192.168.4.1 重新选网）。</div>
      <div class="row">
        <a href="/update" class="btn" style="text-decoration:none">🚀 打开 Wi-Fi 无线升级 (OTA)</a>
        <button class="btn danger" onclick="if(confirm('确认重启像素盒？'))api('/api/reboot',{})">重启设备</button>
      </div>
    </div>
  </div>
</div>

<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);
const MODE_NAMES=['⏰ 炫彩时钟','🐱 赛博宠物','✨ 炫酷动效','🍅 番茄钟','💬 滚动弹幕','🎨 手绘画板','👾 复古游戏','🌤️ 实时天气'];
const PAL=['#00e5ff','#ff2d55','#ff9500','#ffd60a','#30d158','#5e5ce6','#bf5af2','#ff6482','#ffffff','#64d2ff','#a2845e','#000000'];

let curMode=-1, curGame=0, curFx=0, screenOn=true;
let tool='pen', brush='#00e5ff', drawing=false;
let paintQueue=new Map(), paintFlushTimer=null;
let localCanvas=new Uint8Array(768), undoStack=[];
let pollTimer=null, pollBusy=false, userBusyUntil=0, gpioTimer=null, holdTimer=null;

function toast(msg){
  const t=$('toast'); t.textContent=msg; t.style.display='block';
  clearTimeout(t._tm); t._tm=setTimeout(()=>t.style.display='none',1600);
}

async function api(url, body){
  userBusyUntil=Date.now()+60;
  try{
    const opt=body!==undefined?{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}:{};
    const r=await fetch(url,opt);
    const d=await r.json();
    if(d.msg) toast(d.msg);
    if(d.mode!==undefined) syncModeUI(d.mode);
    return d;
  }catch(e){ toast('连接超时，请重试'); return null; }
}

function openPage(name, el){
  document.querySelectorAll('.page').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  $('page-'+name).classList.add('active'); el.classList.add('active');
  if(name!=='sys' && gpioTimer) toggleGpioPoll();
}

function syncModeUI(m){
  if(m===curMode) return;
  curMode=m;
  $('liveModeName').textContent='当前画面：'+(MODE_NAMES[m]||'');
  document.querySelectorAll('.mbtn').forEach(b=>b.classList.toggle('on', +b.dataset.m===m));
  document.querySelectorAll('.subpanel').forEach(s=>s.classList.remove('show'));
  const sub=$('sub-'+m); if(sub) sub.classList.add('show');
  if(m===5) syncCanvasFromDevice();
  if(m===7) loadCnProvinces();
}

function syncSubHighlights(){
  document.querySelectorAll('#fxBtns button').forEach(b=>b.classList.toggle('on', +b.dataset.fx===curFx));
  document.querySelectorAll('#gameBtns button[data-g]').forEach(b=>b.classList.toggle('on', +b.dataset.g===curGame));
}

function syncPowerUI(on){
  screenOn=on;
  const b=$('pwrBtn');
  b.textContent=on?'🌙 息屏':'☀️ 亮屏';
  b.classList.toggle('off',!on);
}

function toggleScreen(){
  syncPowerUI(!screenOn);
  api('/api/set',{screenOn:screenOn});
}

function setMode(m){
  syncModeUI(m);
  api('/api/set',{mode:m});
}
function setFx(idx){
  curFx=idx; syncSubHighlights();
  api('/api/set',{fxIndex:idx,mode:2});
}

function pomoCmd(act){
  api('/api/pomo',{act:act,focus:+$('pFocus').value||25,brk:+$('pBreak').value||5});
}
function pomoPreset(f,b){
  $('pFocus').value=f; $('pBreak').value=b;
  pomoCmd('start');
}

function checkAscii(el){
  $('asciiWarn').style.display=/[^\x20-\x7E]/.test(el.value)?'block':'none';
}
// 正向速度 1(慢)->10(快) 映射为 150ms->25ms
function speedToMs(v){ return Math.round(165 - v * 14); }
function msToSpeed(ms){ return Math.max(1, Math.min(10, Math.round((165 - ms) / 14))); }

function sendMarquee(){
  const hex=$('mRainbow').checked?0:parseInt($('mColor').value.slice(1),16);
  api('/api/set',{mode:4,marqueeText:$('mText').value||'PIXELBOX',marqueeIcon:+$('mIcon').value,marqueeColor:hex,marqueeSpeed:speedToMs(+$('mSpeed').value)});
}
function sendNotify(){
  const hex=parseInt($('mColor').value.slice(1),16);
  api('/api/notify',{text:$('mText').value||'NOTIFY!',icon:+$('mIcon').value,color:hex,duration:6000});
}

function startGame(idx){
  curGame=idx; syncSubHighlights();
  api('/api/game',{index:idx,act:'reset'});
}
function gCmd(dir){
  userBusyUntil=Date.now()+50;
  fetch('/api/game',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({dir:dir})}).catch(()=>{});
}
function holdDir(e,dir){
  e.preventDefault(); stopHold(); gCmd(dir);
  if(curGame===2) holdTimer=setInterval(()=>gCmd(dir),110);
}
function stopHold(){ if(holdTimer){ clearInterval(holdTimer); holdTimer=null; } }

window.addEventListener('keydown', e=>{
  if(['INPUT','SELECT','TEXTAREA'].includes(document.activeElement.tagName)) return;
  if(curMode!==6) return;
  const map={ArrowUp:'up',KeyW:'up',ArrowDown:'down',KeyS:'down',ArrowLeft:'left',KeyA:'left',ArrowRight:'right',KeyD:'right',Space:'up'};
  if(map[e.code]){ e.preventDefault(); gCmd(map[e.code]); }
});

// ======================== 交互式像素画板 (支持手机滑动/填色桶/撤销/批量提交) ========================
(function buildPainter(){
  const sw=$('swatches');
  PAL.forEach((c,i)=>{
    const s=document.createElement('div');
    s.className='sw'+(i===0?' on':''); s.style.background=c; s.dataset.c=c;
    s.onclick=()=>pickColor(c);
    sw.appendChild(s);
  });
  const g=$('paintGrid');
  for(let y=0;y<8;y++){
    for(let x=0;x<32;x++){
      const d=document.createElement('div');
      d.className='px'; d.dataset.x=x; d.dataset.y=y;
      g.appendChild(d);
    }
  }
  const hitCell=(clientX,clientY)=>{
    const el=document.elementFromPoint(clientX,clientY);
    return (el&&el.classList.contains('px'))?el:null;
  };
  g.addEventListener('pointerdown',e=>{
    const cell=hitCell(e.clientX,e.clientY);
    if(!cell) return;
    e.preventDefault();
    pushUndo();
    if(tool==='fill'){ floodFill(+cell.dataset.x,+cell.dataset.y); return; }
    drawing=true;
    applyCell(cell);
  });
  g.addEventListener('pointermove',e=>{
    if(!drawing) return;
    e.preventDefault();
    const cell=hitCell(e.clientX,e.clientY);
    if(cell) applyCell(cell);
  });
  window.addEventListener('pointerup',()=>{ drawing=false; flushPaintQueue(); });
  window.addEventListener('pointercancel',()=>{ drawing=false; flushPaintQueue(); });
})();

function pickColor(c){
  brush=c; $('brushColor').value=c;
  if(tool==='erase') setTool('pen');
  document.querySelectorAll('.sw').forEach(s=>s.classList.toggle('on',s.dataset.c.toLowerCase()===c.toLowerCase()));
}
function setTool(t){
  tool=t;
  $('toolPen').classList.toggle('on',t==='pen');
  $('toolFill').classList.toggle('on',t==='fill');
  $('toolErase').classList.toggle('on',t==='erase');
}

function hexToRgb(hex){
  const v=parseInt(hex.slice(1),16);
  return [(v>>16)&255,(v>>8)&255,v&255];
}
function rgbToHex(r,g,b){
  return ((1<<24)+(r<<16)+(g<<8)+b).toString(16).slice(1);
}

function pushUndo(){
  undoStack.push(new Uint8Array(localCanvas));
  if(undoStack.length>15) undoStack.shift();
}

function applyCell(el){
  const x=+el.dataset.x, y=+el.dataset.y;
  const c=(tool==='erase')?'#000000':brush;
  const [r,g,b]=hexToRgb(c);
  const idx=(x*8+y)*3;
  if(localCanvas[idx]===r && localCanvas[idx+1]===g && localCanvas[idx+2]===b) return;
  localCanvas[idx]=r; localCanvas[idx+1]=g; localCanvas[idx+2]=b;
  el.style.background=(r||g||b)?c:'#080c14';
  paintQueue.set(x+','+y, c.slice(1));
  if(!paintFlushTimer) paintFlushTimer=setTimeout(flushPaintQueue, 55);
}

function flushPaintQueue(){
  if(paintFlushTimer){ clearTimeout(paintFlushTimer); paintFlushTimer=null; }
  if(paintQueue.size===0) return;
  const parts=[];
  paintQueue.forEach((hex,xy)=>parts.push(xy+','+hex));
  paintQueue.clear();
  fetch('/api/canvas/batch',{method:'POST',body:parts.join(';')}).catch(()=>{});
}

function floodFill(sx,sy){
  const si=(sx*8+sy)*3;
  const tr=localCanvas[si], tg=localCanvas[si+1], tb=localCanvas[si+2];
  const [nr,ng,nb]=hexToRgb(brush);
  if(tr===nr && tg===ng && tb===nb) return;
  const stack=[[sx,sy]], cells=$('paintGrid').children, hex=brush.slice(1);
  while(stack.length){
    const [x,y]=stack.pop();
    if(x<0||x>=32||y<0||y>=8) continue;
    const i=(x*8+y)*3;
    if(localCanvas[i]!==tr||localCanvas[i+1]!==tg||localCanvas[i+2]!==tb) continue;
    localCanvas[i]=nr; localCanvas[i+1]=ng; localCanvas[i+2]=nb;
    cells[y*32+x].style.background=(nr||ng||nb)?brush:'#080c14';
    paintQueue.set(x+','+y, hex);
    stack.push([x+1,y],[x-1,y],[x,y+1],[x,y-1]);
  }
  flushPaintQueue();
}

async function undoCanvas(){
  if(undoStack.length===0) return toast('没有可撤销的步骤');
  localCanvas=undoStack.pop();
  renderLocalPaintGrid();
  let hex='';
  for(let i=0;i<localCanvas.length;i++) hex+=localCanvas[i].toString(16).padStart(2,'0');
  await fetch('/api/canvas/full',{method:'POST',body:hex});
  toast('已撤销上一步');
}

function renderLocalPaintGrid(){
  const cells=$('paintGrid').children;
  for(let y=0;y<8;y++){
    for(let x=0;x<32;x++){
      const i=(x*8+y)*3;
      const r0=localCanvas[i],g0=localCanvas[i+1],b0=localCanvas[i+2];
      cells[y*32+x].style.background=(r0||g0||b0)?`rgb(${r0},${g0},${b0})`:'#080c14';
    }
  }
}

async function syncCanvasFromDevice(){
  try{
    const r=await fetch('/api/canvas');
    localCanvas=new Uint8Array(await r.arrayBuffer());
    renderLocalPaintGrid();
  }catch(e){}
}
async function saveCanvas(){ flushPaintQueue(); await api('/api/canvas/save',{}); }
async function clearCanvas(){
  pushUndo();
  localCanvas.fill(0); renderLocalPaintGrid();
  await api('/api/canvas/clear',{});
}
async function loadPreset(p){
  pushUndo();
  await api('/api/canvas/preset',{preset:p});
  setTimeout(syncCanvasFromDevice,120);
}

// ======================== 串行安全实时预览 + 状态心跳（永不请求拥堵） ========================
function getPreviewDelay(){
  if(document.visibilityState!=='visible') return 2000;
  if($('fastPreview').checked) return 180;
  if(curMode===6) return 240;
  return 550;
}
function updatePreviewRate(){ schedulePoll(80); }
function schedulePoll(ms){
  clearTimeout(pollTimer);
  pollTimer=setTimeout(pollFrameLoop, ms!==undefined?ms:getPreviewDelay());
}

async function pollFrameLoop(){
  if(pollBusy || drawing || Date.now()<userBusyUntil || document.visibilityState!=='visible'){ schedulePoll(120); return; }
  pollBusy=true;
  try{
    const r=await fetch('/api/frame',{cache:'no-store'});
    if(!r.ok) throw 0;
    const buf=new Uint8Array(await r.arrayBuffer());
    if(buf.length>=768){
      const ctx=$('liveCanvas').getContext('2d');
      ctx.fillStyle='#080b13'; ctx.fillRect(0,0,320,80);
      for(let x=0;x<32;x++){
        for(let y=0;y<8;y++){
          const i=(x*8+y)*3;
          const r0=buf[i],g0=buf[i+1],b0=buf[i+2];
          ctx.fillStyle=(r0||g0||b0)?`rgb(${r0},${g0},${b0})`:'#131a2a';
          ctx.beginPath(); ctx.arc(x*10+5,y*10+5,3.8,0,6.283); ctx.fill();
        }
      }
    }
    if(buf.length>=778){
      const m=buf[768], bri=buf[769], on=buf[770]===1, gIdx=buf[771], fIdx=buf[772];
      const pRun=buf[773]===1, pBrk=buf[774]===1, pRem=(buf[775]<<8)|buf[776];
      const rssi=buf[777];
      if(m!==curMode) syncModeUI(m);
      if(gIdx!==curGame || fIdx!==curFx){ curGame=gIdx; curFx=fIdx; syncSubHighlights(); }
      if(on!==screenOn) syncPowerUI(on);
      if(document.activeElement!==$('bright')){ $('bright').value=bri; $('briVal').textContent=bri; }
      const mm=String(Math.floor(pRem/60)).padStart(2,'0'), ss=String(pRem%60).padStart(2,'0');
      $('pomoClock').textContent=mm+':'+ss;
      $('pomoStatus').textContent=(pBrk?'休息':'专注')+(pRun?' · 运行中':' · 已暂停');
      const sb=$('statusBadge');
      sb.className='pill ok';
      sb.textContent=rssi?('在线 -'+rssi+'dBm'):'在线';
    }
  }catch(e){
    const sb=$('statusBadge');
    sb.className='pill err';
    sb.textContent='已断开';
  }finally{
    pollBusy=false;
    schedulePoll();
  }
}
document.addEventListener('visibilitychange',()=>{ if(document.visibilityState==='visible') schedulePoll(100); });

// ======================== 硬件调试 ========================
function toggleGpioPoll(){
  if(gpioTimer){
    clearInterval(gpioTimer); gpioTimer=null;
    $('gpioPollBtn').textContent='🔍 开启实时电平检测';
    fetch('/api/gpio/stop',{method:'POST'}).catch(()=>{});
    return;
  }
  $('gpioPollBtn').textContent='⏹ 停止检测';
  const pull=async()=>{
    const d=await api('/api/gpio');
    if(!d||!d.pins) return;
    $('gpioGrid').innerHTML=d.pins.map(p=>`<div class="gchip ${p.v?'hi':'lo'}"><b>${p.name}</b> (GPIO${p.g})<br>${p.v?'HIGH (1)':'LOW (0)'}</div>`).join('');
  };
  pull(); gpioTimer=setInterval(pull,400);
}

function saveButtons(){
  api('/api/set',{
    btnLeftPin:+$('bL').value, btnLeftHigh:$('bLH').checked,
    btnMidPin:+$('bM').value, btnMidHigh:$('bMH').checked,
    btnRightPin:+$('bR').value, btnRightHigh:$('bRH').checked, save:true
  });
}
function saveAudio(){
  api('/api/set',{
    soundEnabled:$('sndEn').checked, volume:+$('sndVol').value,
    dfRxPin:+$('dfRx').value, dfTxPin:+$('dfTx').value, save:true
  });
}
function saveWifi(){
  if(!$('wSsid').value) return toast('请输入 Wi-Fi 名称');
  api('/api/wifi',{ssid:$('wSsid').value,pass:$('wPass').value});
}
let cnProvList=[], cnCityList=[], cnDistList=[], cnProvLoaded=false;
async function fetchCnArea(adcode){
  const r=await fetch(`https://geo.datav.aliyun.com/areas_v3/bound/${adcode}_full.json`,{referrerPolicy:'no-referrer'});
  if(!r.ok) throw new Error(r.status);
  const d=await r.json();
  return (d.features||[]).map(f=>f.properties).filter(p=>p&&p.name&&p.center&&p.center.length===2);
}
async function loadCnProvinces(){
  if(cnProvLoaded) return;
  cnProvLoaded=true;
  const sel=$('cnProv');
  sel.innerHTML='<option value="">正在加载全国省份...</option>';
  try{
    cnProvList=await fetchCnArea(100000);
    sel.innerHTML='<option value="">选择省份...</option>'+cnProvList.map((p,i)=>`<option value="${i}">${p.name}</option>`).join('');
  }catch(e){
    cnProvLoaded=false;
    sel.innerHTML='<option value="">加载失败(点此重试)</option>';
  }
}
async function onCnProvChange(idx){
  const citySel=$('cnCity'), distSel=$('cnDist');
  citySel.innerHTML='<option value="">加载中...</option>'; citySel.disabled=true;
  distSel.innerHTML='<option value="">区 / 县...</option>'; distSel.disabled=true;
  if(idx===''){ citySel.innerHTML='<option value="">市 / 直辖区...</option>'; return; }
  const p=cnProvList[+idx]; if(!p) return;
  try{
    cnCityList=await fetchCnArea(p.adcode);
    const isMuni=cnCityList.length&&cnCityList[0].level==='district';
    citySel.innerHTML=`<option value="">${isMuni?'选择区 / 县...':'选择城市...'}</option>`+cnCityList.map((c,i)=>`<option value="${i}">${c.name}</option>`).join('');
    citySel.disabled=false;
  }catch(e){
    citySel.innerHTML='<option value="">加载失败</option>';
    applyGeoPoint(p.name, p.center[1], p.center[0]);
  }
}
async function onCnCityChange(idx){
  const distSel=$('cnDist');
  distSel.innerHTML='<option value="">区 / 县...</option>'; distSel.disabled=true;
  if(idx==='') return;
  const prov=cnProvList[+$('cnProv').value], c=cnCityList[+idx];
  if(!c) return;
  if(c.level==='district' || !c.childrenNum){
    const label=(prov&&prov.name!==c.name)?`${prov.name.replace(/市$/,'')}·${c.name}`:c.name;
    applyGeoPoint(label, c.center[1], c.center[0]);
    return;
  }
  distSel.innerHTML='<option value="">加载区县...</option>';
  try{
    cnDistList=await fetchCnArea(c.adcode);
    distSel.innerHTML='<option value="">全城 / 选区县...</option>'+cnDistList.map((d,i)=>`<option value="${i}">${d.name}</option>`).join('');
    distSel.disabled=false;
    applyGeoPoint(c.name, c.center[1], c.center[0]);
  }catch(e){
    distSel.innerHTML='<option value="">无下级区县</option>';
    applyGeoPoint(c.name, c.center[1], c.center[0]);
  }
}
function onCnDistChange(idx){
  const c=cnCityList[+$('cnCity').value];
  if(idx===''){ if(c) applyGeoPoint(c.name, c.center[1], c.center[0]); return; }
  const d=cnDistList[+idx]; if(!d) return;
  const label=c?`${c.name.replace(/市$/,'')}·${d.name}`:d.name;
  applyGeoPoint(label, d.center[1], d.center[0]);
}
function applyGeoPoint(name, lat, lon){
  $('wCity').value=name;
  $('wLat').value=Number(lat).toFixed(4);
  $('wLon').value=Number(lon).toFixed(4);
  saveWeather();
}

function wmoText(code, isDay){
  if(code===0) return (isDay===false)?'🌙 晴夜':'☀️ 晴';
  if(code<=2) return (isDay===false)?'🌙 多云':'⛅ 多云';
  if(code===3) return '☁️ 阴';
  if(code===45||code===48) return '🌫️ 雾';
  if((code>=51&&code<=67)||(code>=80&&code<=82)) return '🌧️ 雨';
  if((code>=71&&code<=77)||(code>=85&&code<=86)) return '❄️ 雪';
  if(code>=95) return '⛈️ 雷暴';
  return '🌤️ 天气';
}
function renderWeatherSummary(city, valid, temp, hum, code, isDay){
  const el=$('wSummary');
  if(!valid){ el.textContent=(city||'当前位置')+' · 尚未同步（点右上角立即刷新）'; return; }
  el.textContent=`${city||'当前位置'} · ${wmoText(code,isDay)} · ${Number(temp).toFixed(1)}°C · 湿度 ${hum}%`;
}
async function searchCity(){
  const raw=$('wSearch').value.trim(), box=$('cityList');
  if(!raw) return toast('请输入城市或区县名称');
  box.innerHTML='<div class="hint">⏳ 正在搜索坐标...</div>';
  try{
    let cityFilter='', q=raw;
    const parts=raw.split(/[\s·,，/]+/).filter(Boolean);
    if(parts.length>=2){ cityFilter=parts[0].replace(/[省市]$/,''); q=parts[parts.length-1]; }
    else if(raw.includes('市')&&raw.length>3){ const k=raw.indexOf('市'); cityFilter=raw.slice(0,k); q=raw.slice(k+1); }
    const tries=[q];
    const stripped=q.replace(/(新区|区|县|市|镇)$/,'');
    if(stripped.length>=2 && stripped!==q) tries.push(stripped);
    let results=[];
    for(const term of tries){
      const r=await fetch('https://geocoding-api.open-meteo.com/v1/search?count=12&language=zh&name='+encodeURIComponent(term));
      const d=await r.json();
      if(d.results&&d.results.length){ results=d.results; break; }
    }
    if(cityFilter&&results.length){
      const matched=results.filter(x=>(x.admin1||'').includes(cityFilter)||(x.admin2||'').includes(cityFilter)||(x.admin3||'').includes(cityFilter));
      if(matched.length) results=matched;
    }
    if(!results.length){ box.innerHTML='<div class="hint">未搜到该地名，国内区县建议直接用上方「🇨🇳 省市区」三级下拉精准选择</div>'; return; }
    box.innerHTML=results.slice(0,6).map(x=>{
      const sub=[x.admin1,x.admin2,x.country].filter(Boolean).join(' · ');
      const nm=(x.admin2&&x.admin2!==x.name?`${x.admin2.replace(/市$/,'')}·${x.name}`:x.name).replace(/"/g,'');
      return `<div class="witem" data-n="${nm}" data-la="${x.latitude.toFixed(4)}" data-lo="${x.longitude.toFixed(4)}" onclick="applySearchedCity(this)"><span>📍 ${x.name} <small style="color:var(--sub)">${sub}</small></span><span class="hint">${x.latitude.toFixed(2)}, ${x.longitude.toFixed(2)}</span></div>`;
    }).join('');
  }catch(e){ box.innerHTML='<div class="hint">搜索失败，可直接用上方「🇨🇳 省市区」选择或手动填经纬度</div>'; }
}
function applySearchedCity(el){
  $('cityList').innerHTML='';
  applyGeoPoint(el.dataset.n, el.dataset.la, el.dataset.lo);
}
async function saveWeather(){
  await api('/api/set',{
    mode:7, weatherEnabled:true,
    weatherCity:$('wCity').value||'北京市·海淀区',
    weatherLat:parseFloat($('wLat').value)||39.9593,
    weatherLon:parseFloat($('wLon').value)||116.2981,
    save:true
  });
  refreshWeather();
}
async function refreshWeather(){
  toast('正在刷新实时天气...');
  const d=await api('/api/weather/refresh',{});
  if(d) renderWeatherSummary(d.city, d.valid, d.temp, d.hum, d.code, d.isDay);
}

function saveCarousel(){
  let mask=0;
  [0,1,2,4,5,7].forEach(i=>{ if($('cM'+i)&&$('cM'+i).checked) mask|=(1<<i); });
  api('/api/set',{
    carouselEnabled:$('cEn').checked,
    carouselMask:mask,
    carouselSec:+$('cSec').value||15,
    save:true
  });
}

async function importBackup(input){
  const file=input.files&&input.files[0];
  input.value='';
  if(!file) return;
  try{
    const txt=await file.text();
    JSON.parse(txt);
    if(!confirm('确认用该备份文件恢复全部设置与像素画板？（当前 Wi-Fi 不会被覆盖）')) return;
    const r=await fetch('/api/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:txt});
    const d=await r.json();
    if(d.msg) toast(d.msg);
    if(d.ok) setTimeout(()=>{ init(); syncCanvasFromDevice(); }, 250);
  }catch(e){ toast('备份文件无效，请选择导出的 JSON 文件'); }
}

function saveNight(persist){
  api('/api/set',{
    nightEnabled:$('nEn').checked,
    nightStart:$('nStart').value||'23:00',
    nightEnd:$('nEnd').value||'07:30',
    nightAction:+$('nAct').value,
    nightBright:+$('nBri').value,
    save:!!persist
  });
}
async function syncRtc(){
  await api('/api/rtc/sync',{});
  const c=await api('/api/config');
  if(c) renderRtcInfo(c);
}
function renderRtcInfo(c){
  const el=$('rtcInfo');
  if(c.rtcOk){
    el.innerHTML=`<span style="color:var(--ok)">● 硬件 RTC 已在线</span> (SDA=GPIO${c.rtcSda}, SCL=GPIO${c.rtcScl}) · 离线时间 <b>${c.rtcTime||'待同步'}</b>`;
  }else{
    el.innerHTML=`<span style="color:var(--warn)">○ 未检测到硬件 RTC</span>（当前使用 Wi-Fi 自动对时）`;
  }
}
async function scanWifi(){
  const btn=$('scanWifiBtn'), box=$('wifiList');
  btn.disabled=true; btn.textContent='⏳ 正在扫描附近 2.4G Wi-Fi...';
  box.innerHTML='';
  const d=await api('/api/wifi/scan');
  btn.disabled=false; btn.textContent='🔍 扫描附近 2.4G Wi-Fi';
  if(!d||!d.nets||d.nets.length===0){ box.innerHTML='<div class="hint">未扫到 2.4GHz Wi-Fi，请重试</div>'; return; }
  box.innerHTML=d.nets.map(n=>{
    const bars=n.rssi>-55?'▂▄▆█':(n.rssi>-70?'▂▄▆':'▂▄');
    const esc=n.ssid.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/"/g,'&quot;');
    return `<div class="witem" data-s="${esc}" onclick="pickWifi(this)"><span>📶 ${esc} ${n.enc?'🔒':''}</span><span class="hint">${bars} ${n.rssi}dBm</span></div>`;
  }).join('');
}
function pickWifi(el){
  $('wSsid').value=el.dataset.s;
  $('wPass').value='';
  $('wPass').focus();
  toast('已选中: '+el.dataset.s+'，请输入密码');
}

async function init(){
  const c=await api('/api/config');
  if(!c) return;
  curGame=c.gameIndex||0; curFx=c.fxIndex||0;
  syncModeUI(c.mode); syncSubHighlights(); syncPowerUI(c.screenOn!==false);
  $('ipLabel').textContent=c.ip||'';
  $('bright').value=c.brightness; $('briVal').textContent=c.brightness;
  $('clockStyle').value=c.clockStyle; $('clockSec').checked=c.clockShowSec; $('clockDate').checked=c.clockShowDate;
  $('clockDateIcon').value=(c.clockDateIcon!==undefined)?c.clockDateIcon:1;
  $('mText').value=c.marqueeText; $('mIcon').value=c.marqueeIcon; $('mSpeed').value=msToSpeed(c.marqueeSpeed||65);
  $('mRainbow').checked=(c.marqueeColor===0);
  $('mColor').disabled=(c.marqueeColor===0);
  if(c.marqueeColor) $('mColor').value='#'+c.marqueeColor.toString(16).padStart(6,'0');
  $('pFocus').value=c.pomoFocusMin; $('pBreak').value=c.pomoBreakMin;
  $('matrixLayout').value=c.matrixLayout;
  $('bL').value=c.btnLeftPin; $('bLH').checked=c.btnLeftHigh;
  $('bM').value=c.btnMidPin; $('bMH').checked=c.btnMidHigh;
  $('bR').value=c.btnRightPin; $('bRH').checked=c.btnRightHigh;
  $('sndEn').checked=c.soundEnabled; $('sndVol').value=c.volume;
  $('dfRx').value=c.dfRxPin; $('dfTx').value=c.dfTxPin;
  $('nEn').checked=!!c.nightEnabled;
  if(c.nightStart) $('nStart').value=c.nightStart;
  if(c.nightEnd) $('nEnd').value=c.nightEnd;
  $('nAct').value=c.nightAction||0;
  $('nBri').value=c.nightBright||8; $('nBriVal').textContent=$('nBri').value;
  if($('tzOff') && c.tzOffset!==undefined) $('tzOff').value=String(c.tzOffset);
  $('cEn').checked=!!c.carouselEnabled;
  const cm=(c.carouselMask!==undefined)?c.carouselMask:0x87;
  [0,1,2,4,5,7].forEach(i=>{ if($('cM'+i)) $('cM'+i).checked=!!(cm&(1<<i)); });
  $('cSec').value=c.carouselSec||15; $('cSecVal').textContent=$('cSec').value+'s';
  $('wCity').value=c.weatherCity||'北京市·海淀区';
  if(c.weatherLat!==undefined) $('wLat').value=Number(c.weatherLat).toFixed(4);
  if(c.weatherLon!==undefined) $('wLon').value=Number(c.weatherLon).toFixed(4);
  renderWeatherSummary(c.weatherCity, c.weatherValid, c.weatherTemp, c.weatherHum, c.weatherCode, c.weatherIsDay);
  renderRtcInfo(c);
  $('wSsid').value=c.wifiSsid||'';
  $('apBanner').style.display=c.ap?'block':'none';
  pollFrameLoop();
}
init();
</script>
</body>
</html>)rawliteral";
