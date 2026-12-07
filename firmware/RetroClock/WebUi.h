#pragma once
const char WEB_UI[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#040824"><title>Retro Clock · Control terminal</title>
<style>
:root{
  --bg:#040824;--panel:#0a1038;--well:#020414;--ink:#f8f8f8;--muted:#8898c8;--accent:#e60012;--amber:#fc9838;--line:#485890;--green:#00a800;--error:#d82800;--dot-dim:#182040;
  --card-border:4px double #f8f8f8;--card-shadow:0 0 0 2px #000, 4px 4px 0 #000;--btn-border:2px solid #f8f8f8;--btn-bg:#000;--btn-color:#f8f8f8;--btn-hover:#182050;--btn-primary-bg:#e60012;--btn-primary-color:#fff;
  --screen-bg:#020414;--screen-border:3px solid #485890;--screen-color:#fc9838;--font-stack:"Courier New",Courier,monospace;
}

/* NES 8-BIT THEME */
body.theme-nes{
  --bg:#040824;--panel:#0a1038;--well:#020414;--ink:#f8f8f8;--muted:#8898c8;--accent:#e60012;--amber:#fc9838;--line:#485890;--green:#00a800;--error:#d82800;--dot-dim:#182040;
  --card-border:4px double #f8f8f8;--card-shadow:0 0 0 2px #000, 4px 4px 0 #000;--btn-border:2px solid #f8f8f8;--btn-bg:#000;--btn-color:#f8f8f8;--btn-hover:#182050;--btn-primary-bg:#e60012;--btn-primary-color:#fff;
  --screen-bg:#020414;--screen-border:3px solid #485890;--screen-color:#fc9838;background-image:none;
}

/* EARLY MACINTOSH SYSTEM 6/7 THEME */
body.theme-mac{
  --bg:#b0b0b0;background-image:repeating-conic-gradient(#fff 0% 25%, #000 0% 50%) 50% / 2px 2px;
  --panel:#fff;--well:#efefef;--ink:#000;--muted:#555;--accent:#000;--amber:#000;--line:#000;--green:#006600;--error:#aa0000;--dot-dim:#ccc;
  --card-border:1px solid #000;--card-shadow:3px 3px 0 #000;--btn-border:1px solid #000;--btn-bg:#eee;--btn-color:#000;--btn-hover:#ddd;--btn-primary-bg:#000;--btn-primary-color:#fff;
  --screen-bg:#fff;--screen-border:2px solid #000;--screen-color:#000;
}
body.theme-mac button{border-radius:4px;box-shadow:inset 1px 1px 0 #fff, inset -1px -1px 0 #777, 1px 1px 0 #000}
body.theme-mac .primary{box-shadow:none;border-color:#000}
body.theme-mac .screen{box-shadow:inset 1px 1px 0 #fff, inset -1px -1px 0 #ccc;border:1px solid #000}
body.theme-mac .clock{text-shadow:none;font-weight:900}

/* ATARI 2600 / ARCADE VECTOR CRT THEME */
body.theme-arcade{
  --bg:#050a05;background-image:radial-gradient(ellipse at center, #0a180a 0%, #030603 100%);
  --panel:#0a160a;--well:#030803;--ink:#39ff14;--muted:#208820;--accent:#ffb000;--amber:#ffb000;--line:#1b4d1b;--green:#39ff14;--error:#ff3333;--dot-dim:#0e2b0e;
  --card-border:2px solid #1b4d1b;--card-shadow:inset 0 0 20px rgba(0,255,0,0.06), 0 0 10px rgba(0,255,0,0.12);--btn-border:1px solid #39ff14;--btn-bg:#040904;--btn-color:#39ff14;--btn-hover:#0d260d;--btn-primary-bg:#ffb000;--btn-primary-color:#040904;
  --screen-bg:#020602;--screen-border:2px solid #39ff14;--screen-color:#ffb000;
}
body.theme-arcade .screen{box-shadow:inset 0 0 28px rgba(0,255,0,0.15)}
body.theme-arcade .clock{text-shadow:0 0 12px rgba(255,176,0,0.6)}
body.theme-arcade h1,body.theme-arcade h2,body.theme-arcade .tab-btn.active{text-shadow:0 0 8px rgba(57,255,20,0.5)}

*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.5 var(--font-stack)}
main{max-width:1120px;margin:auto;padding:24px 20px 36px}
.masthead{display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:20px;flex-wrap:wrap}
.brand{display:flex;gap:14px;align-items:center}
.mark{width:44px;height:44px;flex-shrink:0;color:var(--amber)}
.eyebrow,.section-id,.tag,.footer{font-size:11px;letter-spacing:1.5px;text-transform:uppercase}
.eyebrow{margin:0 0 3px;color:var(--muted)}
h1{font-size:26px;line-height:1.1;letter-spacing:2px;margin:0;font-weight:700}
.theme-picker{display:flex;align-items:center;gap:6px;background:var(--well);border:1px solid var(--line);padding:4px 8px}
.theme-label{font-size:11px;font-weight:bold;letter-spacing:1px;color:var(--muted)}
.theme-btn{padding:4px 8px;font-size:11px;font-weight:bold;min-height:28px;border:1px solid var(--line);background:transparent;color:var(--ink);cursor:pointer}
.theme-btn.active{background:var(--amber);color:#000;border-color:var(--amber)}

/* Retro Navigation Tabs */
.retro-nav{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:22px;border-bottom:2px solid var(--line);padding-bottom:12px}
.tab-btn{display:flex;align-items:center;gap:6px;padding:8px 14px;font-size:13px;font-weight:bold;letter-spacing:1px;background:var(--well);border:1px solid var(--line);color:var(--muted);cursor:pointer;min-height:38px}
.tab-btn:hover{color:var(--ink);border-color:var(--amber)}
.tab-btn.active{background:var(--panel);color:var(--ink);border:var(--card-border);box-shadow:var(--card-shadow);color:var(--amber)}
.tab-cursor{font-weight:bold;color:var(--accent)}

.tab-panel{display:none}
.tab-panel.active{display:block;animation:tabFade .15s ease-out}
@keyframes tabFade{from{opacity:.6;transform:translateY(2px)}to{opacity:1;transform:none}}

.card{background:var(--panel);border:var(--card-border);box-shadow:var(--card-shadow);margin:0 0 24px;padding:22px;min-width:0}
.section-head{display:flex;align-items:center;gap:12px;border-bottom:1px solid var(--line);padding-bottom:12px;margin-bottom:16px}
.section-id{color:var(--amber);border:1px solid var(--line);padding:2px 6px;line-height:1.5}
h2{font-size:16px;letter-spacing:1px;line-height:1.4;margin:0;text-transform:uppercase}
.hero{display:grid;grid-template-columns:1fr 1fr;gap:22px;align-items:center}
.screen{background:var(--screen-bg);border:var(--screen-border);padding:18px 20px;position:relative;overflow:hidden}
.screen:after{content:"";position:absolute;inset:0;pointer-events:none;background:repeating-linear-gradient(0deg,transparent 0 3px,rgba(0,0,0,.15) 3px 4px)}
.clock{font-size:clamp(32px,5vw,54px);font-weight:700;line-height:1.1;letter-spacing:-1px;color:var(--screen-color);white-space:nowrap;font-variant-numeric:tabular-nums;margin-top:8px}
.network{white-space:pre-line;overflow-wrap:anywhere;margin:0 0 10px}
.grid{display:grid;grid-template-columns:minmax(0,1.2fr) minmax(0,1fr);gap:24px;align-items:start}
.field{margin:16px 0}.field:first-child{margin-top:0}
label{display:block;margin:0 0 6px}
input:not([type=checkbox]):not([type=range]),select,button,textarea{font:inherit;max-width:100%}
input:not([type=checkbox]):not([type=range]),select,textarea{width:100%;padding:9px 11px;border:1px solid var(--line);background:var(--well);color:var(--ink)}
textarea{font-family:monospace;white-space:pre;line-height:1.3;resize:vertical}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;height:34px;border:0;background:transparent;padding:0;margin:4px 0;cursor:pointer;accent-color:var(--amber)}
input[type=range]::-webkit-slider-runnable-track{height:8px;background:var(--line);border:1px solid var(--ink);border-radius:4px}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;appearance:none;width:22px;height:24px;background:var(--amber);border:2px solid #000;border-radius:3px;margin-top:-9px}
input[type=range]::-moz-range-track{height:8px;background:var(--line);border:1px solid var(--ink);border-radius:4px}
input[type=range]::-moz-range-thumb{width:22px;height:24px;background:var(--amber);border:2px solid #000;border-radius:3px}
input[type=checkbox]{appearance:none;flex:0 0 20px;width:20px;height:20px;margin:0;border:1px solid var(--line);background:var(--well);display:grid;place-content:center}
input[type=checkbox]:checked{background:var(--amber);border-color:var(--amber)}
input[type=checkbox]:checked:before{content:"";width:9px;height:5px;border-left:2px solid #000;border-bottom:2px solid #000;transform:rotate(-45deg) translateY(-1px)}
.check{display:flex;align-items:center;gap:10px;min-height:38px;margin:0;cursor:pointer}
.toggles{padding:6px 0 10px;margin:10px 0;border-bottom:1px solid var(--line)}
.range-label{display:flex;justify-content:space-between;align-items:center;gap:10px}
.readout{font-size:18px;color:var(--amber);font-weight:bold;white-space:nowrap}
small,.muted{color:var(--muted);font-size:12px;line-height:1.6}small{display:block;margin-top:5px}
p{margin:0 0 12px}
button{background:var(--btn-bg);border:var(--btn-border);color:var(--btn-color);padding:8px 14px;cursor:pointer;font-weight:700;text-align:center;line-height:1.4;min-height:40px}
button:hover{background:var(--btn-hover)}button:active{transform:translate(1px,1px)}
.primary{background:var(--btn-primary-bg);color:var(--btn-primary-color);border-color:var(--btn-primary-bg)}.primary:hover{opacity:.9}
button:disabled{opacity:.6;cursor:wait}
details{border:1px solid var(--line);padding:0 14px;margin-top:16px}
summary{cursor:pointer;font-size:13px;padding:10px 0;color:var(--ink)}
details[open] summary{border-bottom:1px solid var(--line);margin-bottom:14px}
.footer{display:flex;justify-content:space-between;gap:20px;color:var(--muted);border-top:1px solid var(--line);margin-top:24px;padding-top:14px;line-height:1.7}
#message{position:sticky;top:10px;background:var(--panel);color:var(--green);border:2px solid var(--green);padding:10px 14px;margin:0 0 18px;display:none;z-index:10;white-space:pre-wrap;box-shadow:var(--card-shadow)}
.live-bezel{background:#050507;border:2px solid #222;border-radius:6px;padding:8px;box-shadow:inset 0 0 14px #000}
#liveMatrix{width:100%;height:auto;display:block}
#livePip{position:fixed;bottom:20px;right:20px;z-index:999;width:340px;max-width:92vw;background:var(--panel);border:var(--card-border);box-shadow:0 12px 32px rgba(0,0,0,.65);display:none;user-select:none}
#livePipHead{display:flex;justify-content:space-between;align-items:center;gap:6px;padding:6px 10px;background:var(--well);border-bottom:1px solid var(--line);cursor:grab;font-size:11px;font-weight:bold;touch-action:none}
#livePipHead:active{cursor:grabbing}
.pip-btn{min-height:24px;padding:2px 8px;font-size:11px;line-height:1.2}
.apps-wrap{position:relative;display:inline-block}
.apps-menu{position:absolute;top:100%;left:0;z-index:200;min-width:250px;background:var(--panel);border:var(--card-border);box-shadow:var(--card-shadow);padding:6px;display:none;margin-top:4px}
.apps-menu.open{display:block}
.apps-sec{font-size:10px;letter-spacing:1px;text-transform:uppercase;color:var(--muted);padding:6px 8px 3px}
.apps-item{display:flex;justify-content:space-between;align-items:center;width:100%;text-align:left;background:transparent;border:1px solid transparent;color:var(--ink);padding:7px 10px;font-size:12px;min-height:32px;cursor:pointer}
.apps-item:hover{background:var(--well);border-color:var(--amber);color:var(--amber)}
.apps-dot{font-size:10px;padding:1px 6px;border:1px solid var(--line)}
.message-options{display:grid;grid-template-columns:1fr 1fr;gap:14px;align-items:start}
.message-options .field{margin:0}
.message-actions{display:flex;gap:10px;flex-wrap:wrap;margin-top:16px}
.badge{display:inline-block;padding:2px 8px;font-size:11px;letter-spacing:1px;text-transform:uppercase}
.badge-online{background:#003800;color:var(--green);border:1px solid var(--green)}
.badge-offline{background:#380000;color:var(--error);border:1px solid var(--error)}
.badge-local{background:#382800;color:var(--amber);border:1px solid var(--amber)}
.clock-list{display:grid;gap:10px;margin:14px 0}
.clock-item{display:flex;justify-content:space-between;align-items:center;background:var(--well);border:1px solid var(--line);padding:10px 12px;gap:10px;flex-wrap:wrap}
.clock-item-info{display:flex;flex-direction:column;gap:2px}
.clock-item-actions{display:flex;gap:8px;align-items:center}
.matrix-preview{background:var(--well);border:2px solid var(--line);padding:12px;display:flex;flex-direction:column;align-items:center;margin:14px 0}
.matrix-canvas{width:100%;max-width:560px;height:auto;aspect-ratio:4/1;background:#000;display:block}
.gallery-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(110px,1fr));gap:8px;margin:12px 0}
.gallery-btn{border:1px solid var(--line);padding:6px 4px;text-align:center;font-size:12px;min-height:50px;display:flex;flex-direction:column;justify-content:center;gap:2px;background:var(--well);color:var(--ink)}
.gallery-btn.active{border-color:var(--amber);background:var(--panel);color:var(--amber)}
.gallery-id{font-weight:bold;font-size:13px}
.gallery-meta{font-size:10px;color:var(--muted)}
.target-bar{display:flex;gap:10px;flex-wrap:wrap;align-items:center;background:var(--well);border:1px solid var(--line);padding:8px 12px;margin-bottom:14px}
.clock-pickers-row{display:flex;gap:12px;flex-wrap:wrap;align-items:center}
.clock-open-btn{background:var(--btn-bg);border:var(--btn-border);color:var(--btn-color);padding:4px 8px;font-size:11px;min-height:28px;cursor:pointer;font-family:inherit;font-weight:bold;text-decoration:none;display:inline-flex;align-items:center}
.clock-open-btn:hover{background:var(--btn-hover)}
.presets-row{display:flex;gap:8px;flex-wrap:wrap;margin-top:10px}
.bri-preset{padding:5px 10px;font-size:12px;min-height:32px}
.chips-bar{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin:6px 0 10px}
.anim-chip{background:var(--well);color:var(--amber);border:1px solid var(--line);padding:3px 8px;font-size:11px;font-family:inherit;font-weight:bold;cursor:pointer;min-height:28px;line-height:1}
.anim-chip:hover{background:var(--amber);color:var(--bg);border-color:var(--amber)}
@media(max-width:760px){
  main{padding:16px 12px}.masthead{align-items:flex-start}
  h1{font-size:22px}.hero,.grid{grid-template-columns:1fr}
  .clock{font-size:clamp(28px,8vw,44px)}.card{padding:16px}
  .message-options{grid-template-columns:1fr;gap:0}.message-actions{flex-direction:column}
}
</style></head><body class="theme-nes">
<main>
<header class="masthead">
  <div class="brand">
    <svg class="mark" viewBox="0 0 48 48" aria-hidden="true" shape-rendering="crispEdges">
      <rect x="1" y="1" width="46" height="46" fill="none" stroke="currentColor" stroke-width="2"/>
      <path d="M10 10h28v28H10z" fill="none" stroke="currentColor" stroke-width="2"/>
      <path d="M22 15h4v9h8v4H22z" fill="currentColor"/>
      <path d="M3 13h5m-5 22h5m32-22h5m-5 22h5" stroke="currentColor" stroke-width="2"/>
    </svg>
    <div>
      <p class="eyebrow" id="clockFriendlyLabel">PROTOTYPE 1</p>
      <h1>RETRO CLOCK</h1>
    </div>
  </div>
  <div class="theme-picker">
    <span class="theme-label">THEME:</span>
    <button type="button" class="theme-btn active" data-theme="nes">NES</button>
    <button type="button" class="theme-btn" data-theme="mac">MAC</button>
    <button type="button" class="theme-btn" data-theme="arcade">ATARI</button>
  </div>
</header>

<div id="message" role="status" aria-live="polite"></div>

<!-- Menu Navigation Tabs -->
<nav class="retro-nav" role="tablist">
  <button type="button" class="tab-btn active" data-tab="tab-clock"><span class="tab-cursor">▶</span> 1. CLOCK</button>
  <div class="apps-wrap">
    <button type="button" class="tab-btn" id="appsMenuBtn"><span class="tab-cursor">&nbsp;</span> 2. APPS ▾</button>
    <div id="appsMenu" class="apps-menu" role="menu">
      <div class="apps-sec">Installed Apps &amp; Plugins</div>
      <div id="appsMenuCustom"></div>
      <div class="apps-sec" style="border-top:1px solid var(--line);margin-top:4px;">Built-In Tools</div>
      <button type="button" class="apps-item" data-open-tab="tab-messages"><span>Messages &amp; Countdown</span><span class="muted">↗</span></button>
      <button type="button" class="apps-item" data-open-tab="tab-animations"><span>Animations (16 Slots)</span><span class="muted">↗</span></button>
      <button type="button" class="apps-item" data-open-tab="tab-integrations"><span>3D Printer / Sync / HA</span><span class="muted">↗</span></button>
      <a class="apps-item" href="/smoker" style="text-decoration:none;"><span>Smoker (TempSpike)</span><span class="muted">↗</span></a>
      <div style="border-top:1px solid var(--line);margin-top:4px;padding-top:4px;">
        <button type="button" class="apps-item" id="openAppsManageBtn" style="color:var(--amber);font-weight:bold;"><span>+ Paste / Manage Apps</span></button>
      </div>
    </div>
  </div>
  <button type="button" class="tab-btn" data-tab="tab-config"><span class="tab-cursor">&nbsp;</span> 3. SETTINGS</button>
  <button type="button" id="pipReopenBtn" class="tab-btn" style="display:none;margin-left:auto;border-color:var(--amber);color:var(--amber);">📺 LIVE</button>
</nav>

<!-- TAB 1: CLOCK & MASTER BRIGHTNESS -->
<div id="tab-clock" class="tab-panel active">
  <section class="card hero" aria-label="Clock status">
    <div class="screen">
      <p class="eyebrow" id="clockLabel" style="margin-bottom:8px;">Clock / live view</p>
      <div id="liveDock"><div id="liveCanvasWrap" class="live-bezel"><canvas id="liveMatrix" width="320" height="80"></canvas></div></div>
      <div style="display:flex;justify-content:space-between;align-items:baseline;margin-top:8px;gap:8px;flex-wrap:wrap;">
        <span id="time" style="font-size:15px;font-weight:bold;color:var(--screen-color);font-variant-numeric:tabular-nums;">--:--</span>
        <span id="heroModeText" style="font-size:11px;color:var(--muted);">Mode: Clock</span>
      </div>
    </div>
    <div>
      <p class="eyebrow">Connection status</p>
      <p id="network" class="network">Connecting to the clock…</p>
      <p id="addresses" class="network muted"></p>
      <div class="target-bar" style="margin:10px 0">
        <span style="font-weight:bold;color:var(--amber)">Sync Targets:</span>
        <span id="clock-pickers-sync" class="clock-pickers-row"></span>
      </div>
      <div style="display:flex;gap:10px;flex-wrap:wrap">
        <button type="button" id="sync" class="primary">Sync time now ↗</button>
        <button type="button" id="renameThisClock">Rename clock ✎</button>
        <button type="button" id="heroFlipPrinter" style="display:none">Flip Clock ↔ Printer</button>
      </div>
    </div>
  </section>

  <!-- Brightness -->
  <section class="card" aria-label="Master brightness">
    <div class="section-head"><span class="section-id">BRIGHTNESS</span><h2 id="briTitle">Display Brightness</h2></div>
    <p class="muted" id="briSub">Adjust display brightness immediately.</p>
    <div class="target-bar">
      <span style="font-weight:bold;color:var(--amber)">Target Clocks:</span>
      <span id="clock-pickers-bri" class="clock-pickers-row"></span>
    </div>
    <div class="field">
      <div class="range-label"><span>Master Level (0 to 15)</span><span class="readout"><output id="quickLevel">0</output> / 15</span></div>
      <input id="quickBrightness" type="range" min="0" max="15" value="0">
      <div class="presets-row">
        <button type="button" class="bri-preset" data-val="0">0 (Min / Night)</button>
        <button type="button" class="bri-preset" data-val="2">2 (Dim)</button>
        <button type="button" class="bri-preset" data-val="7">7 (Medium)</button>
        <button type="button" class="bri-preset" data-val="12">12 (Bright)</button>
        <button type="button" class="bri-preset" data-val="15">15 (Max)</button>
      </div>
      <small>Drag slider or tap preset to sync checked clocks instantly.</small>
    </div>
  </section>

  <!-- Brightness Scheduler & Solar Dimming -->
  <form id="brightSchedForm" class="card" aria-label="Brightness scheduler">
    <div class="section-head"><span class="section-id">SCHEDULER</span><h2>Brightness Scheduler &amp; Solar Dimming</h2></div>
    <p>Automate clock intensity based on exact local sunrise/sunset or fixed clock times. Dim to minimum at night, full brightness by day, and jump to maximum for reminders.</p>
    
    <div class="target-bar">
      <span style="font-weight:bold;color:var(--amber)">Target Clocks:</span>
      <span id="clock-pickers-sched" class="clock-pickers-row"></span>
    </div>

    <div class="toggles">
      <label class="check"><input type="checkbox" id="bsEnabled" name="enabled" checked>Enable automated brightness schedule</label>
      <label class="check"><input type="checkbox" id="bsReminderJump" name="reminderJump" checked>Jump to full brightness (15) during Scheduled Reminders</label>
    </div>

    <!-- Live Status Banner -->
    <div id="bsStatusBanner" style="margin:12px 0;padding:12px 14px;background:var(--well);border:1px solid var(--line);border-radius:4px;font-size:12px;line-height:1.6;">
      <div style="font-weight:bold;color:var(--amber)" id="bsLiveMode">Status: Initializing solar calculations...</div>
      <div class="muted" id="bsLiveMeta">Sunrise: --:-- · Sunset: --:--</div>
    </div>

    <!-- Schedule Mode Selection -->
    <div class="field">
      <label for="bsMode">Schedule Mode</label>
      <select id="bsMode" name="mode">
        <option value="1">Solar Astronomical (Sunrise &amp; Sunset)</option>
        <option value="0">Fixed Clock Times (Daily Schedule)</option>
      </select>
    </div>

    <!-- Intensity Controls -->
    <div style="display:grid;grid-template-columns:1fr 1fr;gap:16px;margin:12px 0;">
      <div class="field">
        <div class="range-label"><span>☀️ Day Brightness</span><span class="readout"><output id="bsDayBriVal">15</output> / 15</span></div>
        <input type="range" id="bsDayBri" name="dayBri" min="0" max="15" value="15">
      </div>
      <div class="field">
        <div class="range-label"><span>🌙 Night Brightness</span><span class="readout"><output id="bsNightBriVal">0</output> / 15</span></div>
        <input type="range" id="bsNightBri" name="nightBri" min="0" max="15" value="0">
      </div>
    </div>

    <!-- Solar Specific Options -->
    <div id="solarOptions">
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:16px;">
        <div class="field">
          <label for="bsSunriseOffset">Sunrise Transition</label>
          <select id="bsSunriseOffset" name="sunriseOffset">
            <option value="-60">60 min before sunrise</option>
            <option value="-30">30 min before sunrise</option>
            <option value="-15">15 min before sunrise</option>
            <option value="0" selected>At Sunrise (0 offset)</option>
            <option value="15">15 min after sunrise</option>
            <option value="30">30 min after sunrise</option>
            <option value="60">60 min after sunrise</option>
          </select>
        </div>
        <div class="field">
          <label for="bsSunsetOffset">Sunset Transition</label>
          <select id="bsSunsetOffset" name="sunsetOffset">
            <option value="-60">60 min before sunset</option>
            <option value="-30">30 min before sunset (twilight dim)</option>
            <option value="-15">15 min before sunset</option>
            <option value="0" selected>At Sunset (0 offset)</option>
            <option value="15">15 min after sunset</option>
            <option value="30">30 min after sunset</option>
            <option value="60">60 min after sunset</option>
          </select>
        </div>
      </div>
      <div class="field" style="margin-top:8px;">
        <label>Geographic Coordinates (for onboard Solar Zenith calculation)</label>
        <div style="display:flex;gap:10px;align-items:center;flex-wrap:wrap;">
          <input type="number" step="0.0001" id="bsLat" name="lat" placeholder="Latitude (e.g. 40.7128)" style="flex:1;min-width:140px;" value="40.7128">
          <input type="number" step="0.0001" id="bsLon" name="lon" placeholder="Longitude (e.g. -74.0060)" style="flex:1;min-width:140px;" value="-74.0060">
          <button type="button" class="btn" id="btnDetectLoc" style="padding:7px 12px;font-size:12px;">📍 Detect My Location</button>
        </div>
        <small class="muted">Calculated on the ESP32 using NOAA formulas with zero external cloud dependencies.</small>
      </div>
    </div>

    <!-- Fixed Times Options -->
    <div id="fixedOptions" style="display:none;">
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:16px;">
        <div class="field">
          <label for="bsDayTime">Day Start Time</label>
          <input type="time" id="bsDayTime" name="dayTime" value="07:00">
        </div>
        <div class="field">
          <label for="bsNightTime">Night Start Time</label>
          <input type="time" id="bsNightTime" name="nightTime" value="20:00">
        </div>
      </div>
    </div>

    <div class="message-actions" style="margin-top:16px;">
      <button type="submit" class="primary">Save brightness schedule ↗</button>
    </div>
  </form>

  <!-- Display & Face Settings (Moved from Tab 6) -->
  <form id="display" class="card">
    <div class="section-head"><span class="section-id">DISPLAY</span><h2>Clock Face &amp; Hardware Options</h2></div>
    <p>Configure clock display mode, 12/24-hour style, colon blinking, and timezone for selected clocks.</p>
    <div class="target-bar">
      <span style="font-weight:bold;color:var(--amber)">Target Clocks:</span>
      <span id="clock-pickers-config" class="clock-pickers-row"></span>
    </div>
    <input id="brightness" name="brightness" type="hidden" value="0">
    <div class="toggles">
      <label class="check"><input type="checkbox" id="on" name="on" checked>Display on</label>
      <label class="check"><input type="checkbox" id="h24" name="h24">24-hour time</label>
      <label class="check"><input type="checkbox" id="zero" name="zero">Leading zero on hour</label>
      <label class="check"><input type="checkbox" id="blink" name="blink" checked>Blink colon</label>
    </div>
    <div class="field"><label for="zonePreset">Timezone</label><select id="zonePreset"><option value="EST5EDT,M3.2.0,M11.1.0">US Eastern (auto DST)</option><option value="CST6CDT,M3.2.0,M11.1.0">US Central (auto DST)</option><option value="MST7MDT,M3.2.0,M11.1.0">US Mountain (auto DST)</option><option value="PST8PDT,M3.2.0,M11.1.0">US Pacific (auto DST)</option><option value="MST7">Arizona (no DST)</option><option value="UTC0">UTC</option><option value="custom">Custom POSIX rule</option></select></div>
    <div class="field"><label for="tz">Timezone rule</label><input id="tz" name="tz" maxlength="79" required value="EST5EDT,M3.2.0,M11.1.0" spellcheck="false"></div>
    <div class="field"><label for="offset">Horizontal position <span class="units">/ pixels</span></label><input id="offset" name="offset" type="number" min="-2" max="2" step="1" value="1" required><small>Positive moves toward minutes; negative toward hours.</small></div>
    <input type="hidden" id="rotation" name="rotation" value="0">
    <input type="checkbox" id="reverse" name="reverse" checked style="display:none">
    <input type="checkbox" id="mx" name="mx" checked style="display:none">
    <input type="checkbox" id="my" name="my" checked style="display:none">
    <label class="check"><input type="checkbox" id="flip180">Flip display 180° (upside down)</label>
    <div class="message-actions"><button type="submit" class="primary">Apply &amp; save display settings ↗</button></div>
  </form>
</div>

<!-- TAB 2: MESSAGES -->
<div id="tab-messages" class="tab-panel">
  <form id="textMessage" class="card">
    <div class="section-head"><span class="section-id">02</span><h2>Send a message</h2></div>
    <p id="messageState" class="message-copy">Now showing: clock</p>
    <div class="target-bar">
      <span style="font-weight:bold;color:var(--amber)">Target Clocks:</span>
      <span id="clock-pickers-msg" class="clock-pickers-row"></span>
    </div>
    <div class="field"><label for="text">Message text</label>
      <div class="chips-bar">
        <span style="font-size:11px;color:var(--muted);text-transform:uppercase;font-weight:bold">Quick Animations:</span>
        <button type="button" class="anim-chip" onclick="insertToken('/wave')">👋 /wave</button>
        <button type="button" class="anim-chip" onclick="insertToken('/eyes')">👀 /eyes</button>
        <button type="button" class="anim-chip" onclick="insertToken('/cat')">🐱 /cat</button>
        <button type="button" class="anim-chip" onclick="insertToken('/pacman')">👾 /pacman</button>
        <button type="button" class="anim-chip" onclick="insertToken('/fireworks')">🎉 /fireworks</button>
        <button type="button" class="anim-chip" onclick="insertToken('/coffee')">☕ /coffee</button>
        <button type="button" class="anim-chip" onclick="insertToken('/heart')">❤️ /heart</button>
      </div>
      <input id="text" name="text" type="text" maxlength="160" required placeholder="Hi kids! /wave Call me please!" autocomplete="off" aria-describedby="textHelp">
      <small id="textHelp">Type a message or use commands like <code>/wave</code>, <code>/eyes</code>, <code>/cat</code>, <code>/pacman</code>, <code>/fireworks</code>, <code>/coffee</code>, or <code>/anim:01</code> for inline 32×8 matrix animations!</small>
    </div>
    <div class="message-options">
      <div class="field"><label for="textMode">Display mode</label><select id="textMode" name="mode"><option value="text">Text only</option><option value="cycle">Alternate text &amp; time</option></select></div>
      <div class="field"><label for="textInterval">Switch every</label><select id="textInterval" name="interval"><option value="1000">1 second</option><option value="2000">2 seconds</option><option value="5000">5 seconds</option></select></div>
      <div class="field"><label for="textSpeed">Scroll speed</label><select id="textSpeed" name="speed"><option value="140">Slow</option><option value="80" selected>Normal</option><option value="40">Fast</option></select></div>
      <div class="field"><label for="textDuration">Show for</label><select id="textDuration" name="duration"><option value="30">30 seconds</option><option value="60" selected>1 minute</option><option value="300">5 minutes</option><option value="600">10 minutes</option><option value="0">Until I return to clock</option></select></div>
    </div>
    <div class="message-actions"><button type="submit" class="primary">Send to selected clocks ↗</button><button type="button" id="returnClock">Return to clock</button></div>
    <small>Dispatches to targeted clocks simultaneously.</small>
  </form>
  <!-- Section 04A: Custom Countdown & Holiday Celebrations -->
  <form id="countdownForm" class="card">
    <div class="section-head"><span class="section-id">04A</span><h2>Event Countdown &amp; Holiday Celebrations</h2></div>
    <p>Configure custom countdowns to Halloween, Christmas, birthdays, and special events. Includes automatic celebration messages on event day and TV OFF integration!</p>

    <!-- Live Status Banner -->
    <div id="cdLiveBanner" style="background:var(--well);border:1px solid var(--amber);padding:14px;border-radius:4px;margin-bottom:16px;">
      <div style="display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px;">
        <div>
          <span id="cdBadge" style="background:var(--amber);color:#000;font-weight:bold;font-size:11px;padding:3px 8px;border-radius:3px;text-transform:uppercase;letter-spacing:1px;">🎃 3 DAYS REMAINING</span>
          <span id="cdDateText" style="margin-left:8px;font-size:12px;color:var(--muted);">Target: Oct 31 (Annual)</span>
        </div>
        <button type="button" id="cdBroadcastBtn" style="font-size:11px;padding:4px 10px;border-color:var(--amber);color:var(--amber);background:transparent;">Broadcast to Clocks ↗</button>
      </div>
      <div style="margin-top:10px;font-size:14px;font-weight:bold;color:var(--text);letter-spacing:0.5px;">
        Countdown Readout: <span id="cdPreviewMsg" style="color:var(--amber);font-family:monospace;font-size:16px;">3 DAYS TO HALLOWEEN!</span>
      </div>
      <div style="margin-top:4px;font-size:12px;color:var(--muted);">
        TV OFF Cadence: <span id="cdPreviewRem" style="color:#fff;font-family:monospace;">TV OFF - 3 DAYS TO HALLOWEEN!</span>
      </div>
    </div>

    <div class="target-bar">
      <span style="font-weight:bold;color:var(--amber)">Target Clocks:</span>
      <span id="clock-pickers-cd" class="clock-pickers-row"></span>
    </div>

    <!-- Presets -->
    <div style="margin-bottom:14px;">
      <label style="font-size:11px;text-transform:uppercase;letter-spacing:1px;color:var(--muted);display:block;margin-bottom:6px;">Quick Holiday Presets</label>
      <div style="display:flex;gap:8px;flex-wrap:wrap;">
        <button type="button" class="btn cd-preset" data-name="HALLOWEEN" data-m="10" data-d="31" data-msg="HAPPY HALLOWEEN!!">🎃 Halloween (Oct 31)</button>
        <button type="button" class="btn cd-preset" data-name="CHRISTMAS" data-m="12" data-d="25" data-msg="MERRY CHRISTMAS!!">🎄 Christmas (Dec 25)</button>
        <button type="button" class="btn cd-preset" data-name="NEW YEAR'S" data-m="1" data-d="1" data-msg="HAPPY NEW YEAR!!">🎆 New Year's (Jan 1)</button>
        <button type="button" class="btn cd-preset" data-name="BIRTHDAY" data-m="" data-d="" data-msg="HAPPY BIRTHDAY!!">🎂 Custom Birthday</button>
      </div>
    </div>

    <div class="toggles">
      <label class="check"><input type="checkbox" id="cdEnabled" name="cdEnabled" checked>Enable countdown engine</label>
      <label class="check"><input type="checkbox" id="cdReminder" name="cdReminder" checked>Include countdown in TV OFF reminder</label>
    </div>

    <div class="message-options">
      <div class="field"><label for="cdName">Event Name</label><input id="cdName" name="cdName" type="text" maxlength="24" required value="HALLOWEEN" autocomplete="off" placeholder="e.g. HALLOWEEN"></div>
      <div class="field"><label for="cdMonth">Target Month</label><select id="cdMonth" name="cdMonth"><option value="1">1 - January</option><option value="2">2 - February</option><option value="3">3 - March</option><option value="4">4 - April</option><option value="5">5 - May</option><option value="6">6 - June</option><option value="7">7 - July</option><option value="8">8 - August</option><option value="9">9 - September</option><option value="10" selected>10 - October</option><option value="11">11 - November</option><option value="12">12 - December</option></select></div>
      <div class="field"><label for="cdDay">Target Day</label><input id="cdDay" name="cdDay" type="number" min="1" max="31" value="31" required></div>
      <div class="field"><label for="cdYear">Target Year (optional)</label><input id="cdYear" name="cdYear" type="number" min="0" max="2099" value="0" placeholder="0 = Annual recurring"><small>0 = Repeats every year</small></div>
    </div>

    <div class="field">
      <label for="cdExcited">Event Day Excited Message</label>
      <input id="cdExcited" name="cdExcited" type="text" maxlength="40" required value="HAPPY HALLOWEEN!!" autocomplete="off" placeholder="e.g. HAPPY HALLOWEEN!!">
      <small>Displayed proudly all day when countdown reaches 0!</small>
    </div>

    <div class="field">
      <label for="cdMode">TV OFF Reminder Format</label>
      <select id="cdMode" name="cdMode">
        <option value="0">Append &mdash; "TV OFF - 3 DAYS TO HALLOWEEN!"</option>
        <option value="1">Replace &mdash; "3 DAYS TO HALLOWEEN!"</option>
      </select>
      <small>Tip: You can also insert <code>{countdown}</code> anywhere in your custom reminder text below.</small>
    </div>

    <div class="message-actions">
      <button type="submit" class="primary">Save countdown settings ↗</button>
      <button type="button" id="cdPreviewTest">Scroll countdown now</button>
    </div>
    <small>Syncs countdown settings to selected clocks. "Scroll countdown now" broadcasts this event message across your clock matrix immediately.</small>
  </form>

  <!-- Section 04B: Scheduled Reminders -->
  <form id="reminder" class="card">
    <div class="section-head"><span class="section-id">04B</span><h2>Scheduled Reminders (TV OFF)</h2></div>
    <p>Autonomous Monday–Friday recurring alerts. During the active window, the display alternates between the reminder message and current local time.</p>
    <div class="target-bar">
      <span style="font-weight:bold;color:var(--amber)">Target Clocks:</span>
      <span id="clock-pickers-reminder" class="clock-pickers-row"></span>
    </div>
    <div class="toggles">
      <label class="check"><input type="checkbox" id="reminderEnabled" name="reminderEnabled" checked>Enable weekday reminder schedule</label>
      <label class="check"><input type="checkbox" id="reminderJump" name="reminderJump" checked>Jump to full brightness (15) during reminder</label>
    </div>
    <div class="field"><label for="reminderText">Reminder text</label><input id="reminderText" name="reminderText" type="text" maxlength="80" required value="TV OFF" autocomplete="off"><small>Displays in alternating cadence with clock during active scheduled minutes. If countdown is active, it automatically combines with this text.</small></div>
    <div class="message-options">
      <div class="field"><label for="reminderStart">Start time</label><input id="reminderStart" name="reminderStart" type="time" value="06:50" required></div>
      <div class="field"><label for="reminderEnd">End time</label><input id="reminderEnd" name="reminderEnd" type="time" value="07:00" required></div>
      <div class="field"><label for="reminderSpeed">Scroll speed</label><select id="reminderSpeed" name="reminderSpeed"><option value="30">30 ms (Very Fast)</option><option value="40" selected>40 ms (Fast - Recommended)</option><option value="50">50 ms (Medium)</option><option value="80">80 ms (Slow)</option></select></div>
      <div class="field"><label for="reminderInterval">Show clock time for</label><select id="reminderInterval" name="reminderInterval"><option value="1000" selected>1 second</option><option value="2000">2 seconds</option><option value="5000">5 seconds</option></select></div>
    </div>
    <div class="message-actions"><button type="submit" class="primary">Save reminder schedule ↗</button><button type="button" id="reminderTest">Test reminder now</button></div>
    <small>Saves schedule to selected clocks. The entire message scrolls across smoothly, shows current time for 1 second, then repeats.</small>
  </form>
</div>

<!-- TAB 3: ANIMATIONS -->
<div id="tab-animations" class="tab-panel">
  <section class="card" id="animCard">
    <div class="section-head"><span class="section-id">03</span><h2>Numbered Animations</h2></div>
    <p>Play 32×8 LED animations from the library (slots 01–16). Supports virtually unlimited frames via flash streaming, continuous loops or play-once with automatic return to clock.</p>
    <div class="target-bar">
      <span style="font-weight:bold;color:var(--amber)">Target Clocks:</span>
      <span id="clock-pickers-anim" class="clock-pickers-row"></span>
    </div>
    <div class="matrix-preview">
      <div style="width:100%;display:flex;justify-content:space-between;margin-bottom:8px"><span style="font-size:11px;letter-spacing:1px;color:var(--amber);text-transform:uppercase" id="animPreviewLabel">SIMULATED PREVIEW · 32×8 LED Matrix</span><span style="font-size:11px;color:var(--muted)" id="animPreviewMeta">FPS: 2 · LOOP: 1</span></div>
      <canvas id="matrixCanvas" class="matrix-canvas" width="640" height="160"></canvas>
    </div>
    <label style="margin-top:14px;font-weight:bold">Select Animation Slot (01–16):</label>
    <div class="gallery-grid" id="galleryGrid"></div>
    <div class="message-actions" style="margin:14px 0"><button type="button" id="playSelectedAnim" class="primary">Play on selected clocks ↗</button><button type="button" id="stopAnim">Stop animation &amp; restore clock</button></div>
    <details><summary>View / Edit RETROANIM/1 source code for active slot</summary>
      <div class="field" style="margin-top:12px"><label for="animSource">RETROANIM/1 Script</label><textarea id="animSource" rows="14" spellcheck="false" placeholder="RETROANIM/1&#10;ID 01&#10;NAME EXAMPLE&#10;FPS 2&#10;LOOP 1&#10;FRAME&#10;................................&#10;END&#10;ENDANIM"></textarea></div>
      <div id="animParseResult" style="display:none;margin-bottom:12px;font-size:12px;font-weight:bold"></div>
      <div class="message-actions"><button type="button" id="previewAnimSource">Validate &amp; preview</button><button type="button" id="saveAnimSource" class="primary">Save to clock memory</button></div>
    </details>
  </section>
</div>

<!-- TAB 4: INTEGRATIONS -->
<div id="tab-integrations" class="tab-panel">
  <!-- 3D Printer Status -->
  <section class="card" aria-label="3D Printer Status">
    <div class="section-head"><span class="section-id">PRINTER</span><h2>3D Printer Monitor</h2></div>
    <div id="prLiveBox" class="screen" style="padding:14px;margin-bottom:12px;">
      <div style="display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px;">
        <strong id="prLiveState" style="color:var(--amber);font-size:1.1rem;">OFF</strong>
        <span id="prLivePct" style="font-size:1.1rem;font-weight:bold;">--%</span>
      </div>
      <div id="prLiveMeta" class="muted" style="font-size:12px;margin-top:6px;">Printer module is disabled.</div>
      <div id="prList" style="margin-top:10px;display:flex;flex-direction:column;gap:6px;"></div>
    </div>
    <div style="display:flex;gap:10px;flex-wrap:wrap;margin-bottom:12px;">
      <button type="button" id="prToggleView" class="primary">Flip Clock ↔ Printer View</button>
      <button type="button" id="prTestBtn">Test Selected Slot</button>
    </div>
    <details id="prSettingsDetails"><summary>Add / Configure 3D Printers (up to 4: Klipper, OctoPrint, PrusaLink, Bambu, Creality)</summary>
      <form id="printerForm" style="margin-top:12px;">
        <div style="display:grid;grid-template-columns:1fr 1fr;gap:12px;">
          <div class="field">
            <label for="prSlot">Printer Slot</label>
            <select id="prSlot" name="slot">
              <option value="0">Printer 1</option>
              <option value="1">Printer 2</option>
              <option value="2">Printer 3</option>
              <option value="3">Printer 4</option>
            </select>
          </div>
          <div class="field">
            <label for="prName">Short Name (for clock ticker)</label>
            <input id="prName" name="name" maxlength="16" placeholder="Kobra X / Ender 3" spellcheck="false">
          </div>
        </div>
        <div class="field">
          <label for="prType">Printer / Server Type</label>
          <select id="prType" name="type">
            <option value="0">Off</option>
            <option value="1">Klipper / Moonraker (Fluidd / Mainsail)</option>
            <option value="2">OctoPrint</option>
            <option value="3">PrusaLink</option>
            <option value="4">Bambu Lab (LAN MQTT :8883)</option>
            <option value="5">Creality OS (Stock K1/K2/V3 :9999)</option>
          </select>
        </div>
        <div style="display:grid;grid-template-columns:2fr 1fr;gap:12px;">
          <div class="field"><label for="prHost">Printer IP or Hostname</label><input id="prHost" name="host" placeholder="192.168.1.159" spellcheck="false"></div>
          <div class="field"><label for="prPort">Port</label><input id="prPort" name="port" type="number" min="1" max="65535" value="7125"></div>
        </div>
        <div class="field" id="prSerialWrap" style="display:none;"><label for="prSerial">Printer Serial Number (Bambu Lab)</label><input id="prSerial" name="serial" placeholder="01S00A..." spellcheck="false"></div>
        <div class="field"><label for="prKey" id="prKeyLabel">API Key / LAN Access Code (optional for Moonraker)</label><input id="prKey" name="apiKey" type="password" placeholder="Leave blank if unchanged or not required" autocomplete="off"></div>
        <div class="field"><label for="prPoll">Poll Interval (seconds)</label><input id="prPoll" name="pollSec" type="number" min="3" max="120" value="10"></div>
        <label class="check"><input type="checkbox" id="prNotifyStart" name="notifyStart" checked>Scroll "PRINT STARTED!" when a print begins</label>
        <label class="check"><input type="checkbox" id="prNotifyDone" name="notifyDone" checked>Scroll "PRINT COMPLETE!" when finished</label>
        <label class="check"><input type="checkbox" id="prAutoSwitch" name="autoSwitch">Auto-switch clock to Printer View when printing starts</label>
        <label class="check"><input type="checkbox" id="prTouchFlip" name="touchFlip" checked>Single-tap touch pad (GPIO7) flips Clock ↔ Printer View</label>
        <button type="submit" class="primary">Save Printer Settings</button>
      </form>
    </details>
  </section>

  <!-- Multi-Clock Gateway -->
  <section class="card" id="gatewayCard">
    <div class="section-head"><span class="section-id">GATEWAY</span><h2>Multi-Clock Sync</h2></div>
    <p class="muted">Optional: link multiple Retro Clocks on your Wi-Fi to control them together.</p>
    <div class="clock-list" id="clockList"><p class="muted">Loading clock registry…</p></div>
    <div class="message-actions"><button type="button" id="scanClocks" class="primary">Scan for clocks on LAN ↗</button><button type="button" id="refreshClocks">Check status</button></div>
    <div id="discoveredBox" style="display:none;margin-top:16px;background:var(--well);border:1px solid var(--amber);padding:14px"><p style="color:var(--amber);margin:0 0 10px;font-weight:bold">Discovered Clocks on Network:</p><div id="discoveredList"></div></div>
    <details><summary>Manual fallback: Add clock by address</summary>
      <div class="field"><label for="manualHost">Clock address or hostname</label><input id="manualHost" placeholder="192.168.1.112 or prototype-2.local" spellcheck="false"></div>
      <div class="field"><label for="manualName">Friendly name</label><input id="manualName" placeholder="e.g. Office Clock" maxlength="32"></div>
      <div class="field"><label for="manualKey">Integration key (optional if pairing on LAN)</label><input id="manualKey" placeholder="32-character hex key" spellcheck="false"></div>
      <button type="button" id="manualAdd">Add to registry</button>
    </details>
  </section>

  <!-- Home Assistant -->
  <section class="card" id="haCard">
    <div class="section-head"><span class="section-id">HA API</span><h2>Home Assistant REST API</h2></div>
    <details><summary>View Endpoints &amp; API Key</summary>
      <div class="field" style="margin-top:10px;"><label for="haEndpoint">Message Endpoint</label><input id="haEndpoint" readonly spellcheck="false"></div>
      <div class="field"><label for="haAnimEndpoint">Animation Endpoint</label><input id="haAnimEndpoint" readonly spellcheck="false"></div>
      <div class="field"><label for="haKey">Integration API Key</label><input id="haKey" readonly spellcheck="false" placeholder="Tap Reveal key below to view"></div>
      <button type="button" id="revealKey">Reveal integration key</button>
    </details>
  </section>

  <!-- Smoker -->
  <section class="card" aria-label="Smoker">
    <div class="section-head"><span class="section-id">SMOKER</span><h2>TempSpike Smoker Mode</h2></div>
    <p class="muted">Optional wireless TempSpike probe receiver &amp; cook graph.</p>
    <a class="button" href="/smoker">Open Smoker Settings &amp; Graph ↗</a>
  </section>
</div>

<!-- TAB 5: SETTINGS -->
<div id="tab-config" class="tab-panel">
  <form id="wifi" class="card"><div class="section-head"><span class="section-id">WI-FI</span><h2>Wi-Fi Network Settings</h2></div>
    <p>Connect this clock to your home Wi-Fi network. Credentials are saved in non-volatile flash.</p>
    <div class="field"><label for="ssid">Network name (SSID)</label><input id="ssid" name="ssid" maxlength="32" required placeholder="MyHomeWiFi" autocomplete="off" spellcheck="false"></div>
    <div class="field"><label for="password">Password</label><input id="password" name="password" type="password" maxlength="64" placeholder="Leave empty for open networks" autocomplete="current-password"></div>
    <button type="submit" class="primary">Connect &amp; save Wi-Fi</button>
  </form>

  <form id="touchForm" class="card" aria-label="Touch Inputs & Sensitivity">
    <div class="section-head"><span class="section-id">TOUCH</span><h2>Touch Pads &amp; Sensitivity (GPIO)</h2></div>
    <p class="muted">Configure up to 4 capacitive touch pads. Lower threshold % = higher sensitivity.</p>
    <div id="touchReadout" class="screen" style="padding:10px 12px;margin-bottom:12px;font-size:12px;">Waiting for touch telemetry…</div>
    <div id="touchPadRows" style="display:grid;gap:10px;margin-bottom:12px;"></div>
    <div class="message-actions">
      <button type="submit" class="primary">Save Touch Settings</button>
      <button type="button" id="touchCalBtn">Recalibrate Baselines</button>
    </div>
  </form>

  <section class="card" id="otaCard"><div class="section-head"><span class="section-id">OTA</span><h2>Over-The-Air Firmware Update</h2></div>
    <p>Upload a compiled <code>firmware.bin</code> over Wi-Fi without needing a USB cable.</p>
    <div style="display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin:12px 0;">
      <input type="file" id="otaFile" accept=".bin" style="background:var(--bg);color:var(--text);border:1px solid var(--line);padding:7px 10px;border-radius:4px;font-family:inherit;font-size:12px;flex:1;min-width:200px;">
      <button type="button" class="btn" id="otaBtn" style="border-color:var(--amber);color:var(--amber);">Upload &amp; Flash OTA</button>
    </div>
    <div id="otaStatus" style="font-size:12px;color:var(--muted);min-height:18px;"></div>
  </section>
</div>

<!-- DYNAMIC APPLET VIEW / CONFIG -->
<div id="tab-app-view" class="tab-panel">
  <section class="card">
    <div class="section-head"><span class="section-id" id="avIdBadge">APP</span><h2 id="avTitle">Applet</h2></div>
    <p class="muted" id="avDesc"></p>
    <div class="screen" style="padding:12px 14px;margin-bottom:14px;">
      <div style="display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;">
        <strong id="avStatus" style="color:var(--amber)">Idle</strong>
        <span id="avRunBadge" class="badge badge-offline">OFF</span>
      </div>
      <div id="avError" style="color:var(--error);font-size:12px;margin-top:6px;display:none;"></div>
      <pre id="avLogs" class="muted" style="font-size:11px;margin:8px 0 0;white-space:pre-wrap;display:none;"></pre>
    </div>
    <div class="toggles" style="border-top:1px solid var(--line);padding-top:10px;">
      <label class="check"><input type="checkbox" id="avEnabled">Enabled (runs automatically)</label>
      <label class="check"><input type="checkbox" id="avPinTap">Run on Top Touch Tap (GPIO7)</label>
    </div>
    <div class="message-actions" style="margin-bottom:16px;">
      <button type="button" id="avOpenUiBtn" class="primary" style="display:none;">Open Plugin UI 🧩</button>
      <button type="button" id="avTriggerBtn" class="primary">Run / Trigger Now ▶</button>
      <button type="button" id="avEditCodeBtn">Edit Code ✎</button>
      <button type="button" id="avDeleteBtn">Delete App</button>
    </div>
    <form id="avConfigForm" style="border-top:1px solid var(--line);padding-top:14px;display:none;">
      <h3 style="margin:0 0 10px;font-size:14px;color:var(--amber);">App Settings</h3>
      <div id="avInputs"></div>
      <button type="submit" class="primary">Save Settings</button>
    </form>
  </section>
</div>

<!-- TIER-2 PLUGIN DASHBOARD VIEW -->
<div id="tab-plugin-view" class="tab-panel">
  <section class="card">
    <div style="display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:10px;">
      <div style="display:flex;align-items:center;gap:8px;">
        <span class="section-id" id="pvBadge">PLUGIN</span>
        <h2 id="pvTitle" style="margin:0;">Plugin</h2>
      </div>
      <div style="display:flex;gap:6px;flex-wrap:wrap;">
        <button type="button" id="pvReloadBtn">Reload ↻</button>
        <a id="pvNewTabBtn" class="tab-btn" target="_blank" style="text-decoration:none;border:1px solid var(--line);">Open Tab ↗</a>
        <button type="button" id="pvCfgBtn" style="display:none;">Lua &amp; Settings ⚙</button>
        <button type="button" id="pvDelBtn">Uninstall</button>
      </div>
    </div>
    <iframe id="pvFrame" style="width:100%;min-height:460px;border:1px solid var(--line);background:#0c0f12;" title="Plugin Dashboard"></iframe>
  </section>
</div>

<!-- PASTE / MANAGE APPLETS -->
<div id="tab-apps-manage" class="tab-panel">
  <form id="amSaveForm" class="card">
    <div class="section-head"><span class="section-id">APP CODE</span><h2>Paste or Edit Applet (Lua)</h2></div>
    <p>Paste Hubitat-style applet code below and click Save—no compiling or reboot required!</p>
    <div class="field">
      <label for="amId">App ID (leave blank to auto-name from <code>-- @name</code>)</label>
      <input id="amId" name="id" maxlength="20" placeholder="e.g. weather" spellcheck="false">
    </div>
    <div class="field">
      <label for="amCode">Lua Applet Code</label>
      <textarea id="amCode" name="code" rows="16" spellcheck="false" placeholder="-- @name My Applet&#10;-- @desc What it does&#10;-- @input msg text &quot;Message&quot; &quot;HELLO!&quot;&#10;&#10;function onTrigger()&#10;  clock.scroll(app.cfg(&quot;msg&quot;), 40)&#10;end"></textarea>
    </div>
    <div class="message-actions">
      <button type="button" id="amSaveTrigBtn" class="primary">Save &amp; Trigger ▶</button>
      <button type="submit">Save Only</button>
      <button type="button" id="amSaveOpenBtn">Save &amp; Open App ↗</button>
      <button type="button" id="amTrigNowBtn">Trigger ▶</button>
      <button type="button" id="amCopyAiBtn">Copy AI Prompt Cheat-Sheet 📋</button>
    </div>
    <div id="amLiveBox" style="margin-top:12px;padding:10px 12px;border:1px solid var(--line);background:var(--well);display:none;">
      <div style="display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;">
        <span style="font-size:11px;color:var(--muted);">LIVE STATUS: <strong id="amLiveStatus" style="color:var(--amber);">—</strong></span>
        <span id="amLiveBadge" class="badge badge-offline">OFF</span>
      </div>
      <div id="amLiveError" style="color:var(--error);font-size:12px;margin-top:6px;display:none;"></div>
      <pre id="amLiveLogs" class="muted" style="font-size:11px;margin:6px 0 0;white-space:pre-wrap;display:none;"></pre>
    </div>
    <div id="amAiWrap" style="display:none;margin-top:12px;">
      <label for="amAiBox" class="muted">AI Prompt Cheat-Sheet (paste into ChatGPT / Gemini / Claude):</label>
      <textarea id="amAiBox" rows="8" readonly spellcheck="false"></textarea>
    </div>
  </form>

  <section class="card">
    <div class="section-head"><span class="section-id">GITHUB / PACKAGES</span><h2>Install Plugin or Applet (GitHub / Folder)</h2></div>
    <p class="muted">Install <strong>Tier-2 Packaged Plugins</strong> (custom web UI + Lua) or <strong>Tier-1 Lua Applets</strong> straight over Wi-Fi, or upload a local plugin folder from your computer.</p>
    <div class="field">
      <label for="ghCatalogUrl">GitHub Catalog or Raw File URL (<code>catalog.json</code>, <code>manifest.json</code>, or <code>.lua</code>)</label>
      <div style="display:flex;gap:8px;flex-wrap:wrap;">
        <input id="ghCatalogUrl" style="flex:1;min-width:220px;" value="https://raw.githubusercontent.com/AdamDBean/RetroClock/main/catalog.json" placeholder="https://raw.githubusercontent.com/user/repo/main/catalog.json" spellcheck="false">
        <button type="button" id="ghFetchBtn" class="primary">Browse Catalog</button>
        <button type="button" id="ghInstallUrlBtn">Install URL</button>
      </div>
    </div>
    <div id="ghCatalogList" class="clock-list" style="margin-bottom:12px;"></div>
    <div style="border-top:1px solid var(--line);padding-top:12px;margin-top:8px;">
      <label class="muted" style="display:block;margin-bottom:6px;">Local Plugin Folder Upload (select folder containing <code>manifest.json</code> + <code>index.html</code> + optional <code>app.lua</code>):</label>
      <div style="display:flex;gap:8px;align-items:center;flex-wrap:wrap;">
        <input type="file" id="plFolderInput" webkitdirectory multiple style="max-width:300px;">
        <button type="button" id="plFolderBtn">Upload Plugin Folder</button>
        <span id="plUploadStatus" class="muted" style="font-size:12px;"></span>
      </div>
    </div>
    <div style="border-top:1px solid var(--line);padding-top:12px;margin-top:12px;">
      <div class="muted" style="font-size:11px;margin-bottom:6px;text-transform:uppercase;letter-spacing:1px;">Installed Packaged Plugins</div>
      <div id="plInstalledList" class="clock-list"></div>
    </div>
  </section>

  <section class="card">
    <div class="section-head"><span class="section-id">STARTERS</span><h2>Starter Applet Library</h2></div>
    <p class="muted">1-click install or reset built-in Lua starter applets:</p>
    <div id="amStarterList" class="clock-list"></div>
  </section>
</div>

<div id="livePip" role="dialog" aria-label="Live Clock View">
  <div id="livePipHead">
    <span style="color:var(--amber)">● LIVE VIEW</span>
    <div style="display:flex;gap:4px;">
      <button type="button" id="pipSizeBtn" class="pip-btn" title="Cycle PiP size">M</button>
      <button type="button" id="pipDockBtn" class="pip-btn" title="Return to Clock tab">↖</button>
      <button type="button" id="pipCloseBtn" class="pip-btn" title="Close PiP">✕</button>
    </div>
  </div>
  <div id="livePipBody" style="padding:8px;"></div>
</div>

<footer class="footer"><div>Retro LED Clock · Multi-Clock Gateway v2.0</div><div id="footerStatus">Dual-Clock Ready</div></footer>
</main>

<script>
const $=id=>document.getElementById(id);
let token='',loaded=false,currentAnimSlot='01',simInterval=null,brightnessDebounce=null;

// Navigation Tabs & Apps Dropdown
function switchToTab(target,isAppTab){
  document.querySelectorAll('.tab-btn[data-tab],#appsMenuBtn').forEach(b=>{
    b.classList.remove('active');
    const cur=b.querySelector('.tab-cursor');
    if(cur)cur.innerHTML='&nbsp;';
  });
  const btn=isAppTab?$('appsMenuBtn'):document.querySelector(`.tab-btn[data-tab="${target}"]`);
  if(btn){
    btn.classList.add('active');
    const cur=btn.querySelector('.tab-cursor');
    if(cur)cur.textContent='▶';
  }
  document.querySelectorAll('.tab-panel').forEach(p=>p.classList.remove('active'));
  const panel=$(target);
  if(panel)panel.classList.add('active');
  if($('appsMenu'))$('appsMenu').classList.remove('open');
  if(typeof syncLivePip==='function')syncLivePip(target);
}
document.querySelectorAll('.tab-btn[data-tab]').forEach(btn=>{
  btn.onclick=()=>switchToTab(btn.dataset.tab,false);
});
if($('appsMenuBtn'))$('appsMenuBtn').onclick=e=>{
  e.stopPropagation();
  if($('appsMenu'))$('appsMenu').classList.toggle('open');
};
document.addEventListener('click',e=>{
  if($('appsMenu')&&!e.target.closest('.apps-wrap'))$('appsMenu').classList.remove('open');
});
document.querySelectorAll('[data-open-tab]').forEach(btn=>{
  btn.onclick=()=>switchToTab(btn.dataset.openTab,true);
});
if($('openAppsManageBtn'))$('openAppsManageBtn').onclick=()=>openAppsManage();

// Retro Theme Switching
function applyTheme(theme){
  document.body.classList.remove('theme-nes','theme-mac','theme-arcade');
  document.body.classList.add('theme-'+theme);
  document.querySelectorAll('.theme-btn').forEach(b=>{
    b.classList.toggle('active',b.dataset.theme===theme);
  });
  try{localStorage.setItem('retro_clock_theme',theme);}catch(e){}
}
document.querySelectorAll('.theme-btn').forEach(b=>{
  b.onclick=()=>applyTheme(b.dataset.theme);
});
const savedTheme=(()=>{try{return localStorage.getItem('retro_clock_theme')||'nes';}catch(e){return 'nes';}})();
applyTheme(savedTheme);

function insertToken(tok){
  const el=$('text');if(!el)return;
  const v=el.value.trim();
  el.value=(v.length>0?(v+' '):'')+tok+' ';
  el.focus();
}

function notice(msg,err=false){
  const el=$('message');el.textContent=msg;el.className=err?'error':'';
  el.style.display='block';setTimeout(()=>{el.style.display='none'},err?8000:4000);
}

// Canvas LED Matrix Simulator (32x8)
const canvas=$('matrixCanvas');const ctx=canvas.getContext('2d');
function renderSimulator(frames,fps=2,loop=true){
  if(simInterval){clearInterval(simInterval);simInterval=null;}
  if(!frames||!frames.length){drawFrame([0,0,0,0,0,0,0,0]);return;}
  let cur=0;drawFrame(frames[cur]);
  if(frames.length===1)return;
  const intervalMs=Math.max(100,Math.floor(1000/Math.max(1,fps)));
  simInterval=setInterval(()=>{
    cur++;
    if(cur>=frames.length){
      if(!loop){clearInterval(simInterval);simInterval=null;return;}
      cur=0;
    }
    drawFrame(frames[cur]);
  },intervalMs);
}

function drawFrame(frameData){
  const w=canvas.width,h=canvas.height;
  ctx.fillStyle='#000';ctx.fillRect(0,0,w,h);
  const cols=32,rows=8,dotR=6,gapX=w/cols,gapY=h/rows;
  const style=getComputedStyle(document.body);
  const colorOn=style.getPropertyValue('--amber').trim()||'#fc9838';
  const colorOff=style.getPropertyValue('--dot-dim').trim()||'#182040';

  for(let r=0;r<rows;++r){
    const rowBits=(frameData&&frameData[r]!==undefined)?frameData[r]:0;
    for(let c=0;c<cols;++c){
      const on=(rowBits&(1<<c))!==0;
      ctx.beginPath();
      ctx.arc(c*gapX+gapX/2,r*gapY+gapY/2,dotR,0,2*Math.PI);
      ctx.fillStyle=on?colorOn:colorOff;
      ctx.fill();
    }
  }
}

// Client-side RETROANIM/1 parser
function parseClientAnim(text){
  const lines=text.split(/\r?\n/).map(l=>l.trim()).filter(l=>l.length&&!l.startsWith('//')&&!l.startsWith(';'));
  if(!lines.length)throw Error("Empty file");
  if(lines[0]!=='RETROANIM/1')throw Error("Missing 'RETROANIM/1' header");
  let id='',name='UNTITLED',fps=2,loop=true;
  const frames=[];let inFrame=false;let curFrame=[];let curRow=0;
  for(let i=1;i<lines.length;++i){
    const l=lines[i];
    if(l==='ENDANIM')break;
    if(l.startsWith('ID ')){id=l.substring(3).trim();continue;}
    if(l.startsWith('NAME ')){name=l.substring(5).trim();continue;}
    if(l.startsWith('FPS ')){fps=Math.min(10,Math.max(1,parseInt(l.substring(4))||2));continue;}
    if(l.startsWith('LOOP ')){loop=(l.substring(5).trim()!=='0');continue;}
    if(l==='FRAME'){
      if(inFrame)throw Error("FRAME inside FRAME at line "+(i+1));
      inFrame=true;curFrame=[];curRow=0;continue;
    }
    if(l==='END'){
      if(!inFrame)throw Error("Unexpected END at line "+(i+1));
      if(curRow!==8)throw Error("Frame has "+curRow+" rows; exactly 8 required");
      frames.push(curFrame);inFrame=false;continue;
    }
    if(inFrame){
      if(curRow>=8)throw Error("Frame exceeds 8 rows");
      if(l.length!==32)throw Error("Row "+curRow+" has "+l.length+" pixels; exactly 32 required");
      let rowBits=0;
      for(let x=0;x<32;++x){
        if(l[x]==='#')rowBits|=(1<<x);
        else if(l[x]!=='.')throw Error("Invalid character '"+l[x]+"' (only '#' and '.' allowed)");
      }
      curFrame.push(rowBits);curRow++;
    }
  }
  if(!frames.length)throw Error("No valid frames found");
  return {id,name,fps,loop,frames};
}

async function status(){
  try{
    const r=await fetch('/api/status',{cache:'no-store'});
    if(!r.ok)throw Error('Status unavailable');
    const s=await r.json();token=s.token;lastUiMode=s.mode||'clock';
    $('clockFriendlyLabel').textContent=s.name||'Prototype 1';
    $('clockLabel').textContent=(s.name||'Clock')+' / local time';
    $('time').textContent=s.time;
    $('network').textContent=(s.connected?'Wi-Fi: '+s.ssid:'Wi-Fi disconnected')+'\n'+(s.timeValid?'Clock time set':'Waiting for NTP');
    const localUrl='http://'+s.hostname+'.local';
    const ipUrl=s.ip?('http://'+s.ip):'';
    $('addresses').innerHTML=(s.ip?`URL: <a href="${localUrl}" style="color:var(--amber)">${localUrl}</a> · <a href="${ipUrl}" style="color:var(--ink)">${ipUrl}</a>`:'')+(s.ap?`<br>Setup AP: ${s.apName} (http://192.168.4.1)`:'');
    if($('touchReadout')&&Array.isArray(s.touchPads)){
      const activePads=s.touchPads.filter(p=>p.pin>=0);
      if(!activePads.length){$('touchReadout').innerHTML='<span class="muted">No touch pads enabled.</span>';}
      else{
        $('touchReadout').innerHTML=activePads.map(p=>{
          const sign=p.pct>=0?'+':'';
          const col=p.active?'var(--green)':'var(--muted)';
          return `<div style="color:${col};display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap;"><strong>Pad ${p.slot+1} (GPIO${p.pin}, ${p.sens}%)</strong><span>${p.raw} / base ${p.base} (${sign}${p.pct}%)${p.active?' — TOUCHED!':''}</span></div>`;
        }).join('');
      }
      if(!loaded && typeof renderTouchPadForm==='function')renderTouchPadForm(s.touchPads);
    }
    $('haEndpoint').value=(s.ip?'http://'+s.ip:location.origin)+'/api/message';
    $('haAnimEndpoint').value=(s.ip?'http://'+s.ip:location.origin)+'/api/animation';
    $('reminderTest').textContent=s.reminderTestActive?'Stop reminder test':'Test reminder now';
    
    let modeText='Mode: Clock';
    if(s.animActive)modeText='Animation: '+(s.animName||s.animId||'Active');
    else if(s.mode==='cycle')modeText=(s.messageSource==='schedule'?'Scheduled: ':s.messageSource==='reminder-test'?'Testing: ':'Alternating: ')+s.text+' ↔ time ('+(s.textInterval/1000)+'s)';
    else if(s.mode==='text')modeText='Showing: '+s.text;
    $('messageState').textContent=modeText;
    $('heroModeText').textContent=modeText;

    // Update live scheduler status
    if($('bsLiveMode') && s.schedEnabled !== undefined){
      const riseH = Math.floor(s.sunrise/60);
      const riseM = String(s.sunrise%60).padStart(2,'0');
      const setH = Math.floor(s.sunset/60);
      const setM = String(s.sunset%60).padStart(2,'0');
      const riseFmt = ((riseH%12)||12) + ':' + riseM + (riseH<12?' AM':' PM');
      const setFmt = ((setH%12)||12) + ':' + setM + (setH<12?' AM':' PM');
      
      if(s.schedEnabled){
        const modeLabel = s.isDay ? '☀️ DAY MODE (Level ' + s.dayBri + ')' : '🌙 NIGHT MODE (Level ' + s.nightBri + ')';
        const override = (s.reminderTestActive || (s.mode==='cycle' && s.reminderJump)) ? ' <span style="color:#ff5">[REMINDER OVERRIDE: 15]</span>' : '';
        $('bsLiveMode').innerHTML = 'Status: <span style="color:' + (s.isDay ? 'var(--amber)' : '#8bf') + '">' + modeLabel + '</span>' + override;
        $('bsLiveMeta').textContent = (s.schedMode == 1 ? 'Solar Astronomical: Sunrise ' + riseFmt + ' · Sunset ' + setFmt : 'Fixed Times: Day ' + String(Math.floor(s.dayTime/60)).padStart(2,'0')+':'+String(s.dayTime%60).padStart(2,'0') + ' · Night ' + String(Math.floor(s.nightTime/60)).padStart(2,'0')+':'+String(s.nightTime%60).padStart(2,'0'));
      } else {
        $('bsLiveMode').innerHTML = 'Status: <span style="color:var(--muted)">Schedule Disabled (Manual Intensity: ' + s.brightness + ')</span>';
        $('bsLiveMeta').textContent = 'Calculated Sunrise: ' + riseFmt + ' · Sunset: ' + setFmt;
      }
    }

    // Update live countdown status banner
    if($('cdBadge') && s.cdDays !== undefined){
      const d = s.cdDays;
      const isToday = (d === 0);
      $('cdBadge').innerHTML = isToday ? '🎉 EVENT DAY!' : ('🎃 ' + d + (d===1?' DAY':' DAYS') + ' REMAINING');
      $('cdBadge').style.background = isToday ? '#4caf50' : 'var(--amber)';
      $('cdBadge').style.color = '#000';
      const mNames = ['','Jan','Feb','Mar','Apr','May','Jun','Jul','Aug','Sep','Oct','Nov','Dec'];
      $('cdDateText').textContent = 'Target: ' + (mNames[s.cdMonth]||s.cdMonth) + ' ' + s.cdDay + (s.cdYear > 0 ? (' ' + s.cdYear) : ' (Annual)');
      $('cdPreviewMsg').textContent = s.cdText || '';
      $('cdPreviewRem').textContent = s.cdRemPreview || '';
    }

    if(s.printer && typeof updatePrinterUi==='function')updatePrinterUi(s.printer);
    if(s.apps && typeof renderAppsMenu==='function')renderAppsMenu(s.apps);
    if($('heroFlipPrinter'))$('heroFlipPrinter').style.display=(s.printer&&s.printer.enabled)?'inline-flex':'none';
    if(!loaded){
      if(s.printer && typeof loadPrinterForm==='function')loadPrinterForm(s.printer);
      for(const id of ['brightness','rotation','tz','offset'])$(id).value=s[id];
      for(const id of ['on','h24','zero','blink','reverse','mx','my'])$(id).checked=s[id];
      if($('flip180'))$('flip180').checked=(!s.reverse && !s.mx && !s.my && Number(s.rotation)===0);
      $('quickBrightness').value=s.brightness;
      if($('quickLevel'))$('quickLevel').textContent=s.brightness;
      if($('level'))$('level').textContent=s.brightness;
      $('reminderEnabled').checked=s.reminderEnabled;
      $('reminderText').value=s.reminderText;
      $('reminderStart').value=String(Math.floor(s.reminderStart/60)).padStart(2,'0')+':'+String(s.reminderStart%60).padStart(2,'0');
      $('reminderEnd').value=String(Math.floor(s.reminderEnd/60)).padStart(2,'0')+':'+String(s.reminderEnd%60).padStart(2,'0');
      $('reminderInterval').value=s.reminderInterval;
      if($('reminderSpeed'))$('reminderSpeed').value=s.reminderSpeed||40;
      if($('reminderJump'))$('reminderJump').checked=s.reminderJump;
      if($('bsEnabled'))$('bsEnabled').checked=s.schedEnabled;
      if($('bsReminderJump'))$('bsReminderJump').checked=s.reminderJump;
      if($('bsMode')){
        $('bsMode').value=s.schedMode;
        $('solarOptions').style.display=s.schedMode==1?'block':'none';
        $('fixedOptions').style.display=s.schedMode==0?'block':'none';
      }
      if($('bsDayBri'))$('bsDayBri').value=s.dayBri;
      if($('bsDayBriVal'))$('bsDayBriVal').textContent=s.dayBri;
      if($('bsNightBri'))$('bsNightBri').value=s.nightBri;
      if($('bsNightBriVal'))$('bsNightBriVal').textContent=s.nightBri;
      if($('bsSunriseOffset'))$('bsSunriseOffset').value=s.sunriseOffset;
      if($('bsSunsetOffset'))$('bsSunsetOffset').value=s.sunsetOffset;
      if($('bsLat'))$('bsLat').value=s.lat;
      if($('bsLon'))$('bsLon').value=s.lon;
      if($('bsDayTime'))$('bsDayTime').value=String(Math.floor(s.dayTime/60)).padStart(2,'0')+':'+String(s.dayTime%60).padStart(2,'0');
      if($('bsNightTime'))$('bsNightTime').value=String(Math.floor(s.nightTime/60)).padStart(2,'0')+':'+String(s.nightTime%60).padStart(2,'0');

      if($('cdEnabled'))$('cdEnabled').checked=s.cdEnabled;
      if($('cdReminder'))$('cdReminder').checked=s.cdReminder;
      if($('cdName'))$('cdName').value=s.cdName||'HALLOWEEN';
      if($('cdMonth'))$('cdMonth').value=s.cdMonth||10;
      if($('cdDay'))$('cdDay').value=s.cdDay||31;
      if($('cdYear'))$('cdYear').value=s.cdYear||0;
      if($('cdExcited'))$('cdExcited').value=s.cdExcited||'HAPPY HALLOWEEN!!';
      if($('cdMode'))$('cdMode').value=s.cdMode||0;

      $('ssid').value=s.savedSsid;
      $('zonePreset').value=[...$('zonePreset').options].some(o=>o.value===s.tz)?s.tz:'custom';
      loaded=true;
      loadClocks();
      loadGallery();
    }
  }catch(e){$('network').textContent='Connecting to clock…'}
}

async function post(path,data){
  if(!token)throw Error('Wait for clock connection…');
  data.set('_token',token);
  const r=await fetch(path,{method:'POST',body:data});
  const s=await r.json();
  if(!r.ok)throw Error(s.message||'Request failed');
  notice(s.message||'Done');return s;
}

let enrolledClocks=[];

function renderClockPickers(){
  const multi=enrolledClocks && enrolledClocks.length>1;
  document.querySelectorAll('.target-bar').forEach(tb=>{tb.style.display=multi?'flex':'none';});
  if($('briTitle'))$('briTitle').textContent=multi?'Dual-Clock Master Intensity':'Display Brightness';
  if($('briSub'))$('briSub').textContent=multi?'Adjust brightness across selected clocks. Changes broadcast immediately.':'Adjust display brightness immediately.';
  const groups=['sync','bri','config','msg','anim','reminder','sched','cd'];
  groups.forEach(g=>{
    const el=$('clock-pickers-'+g);
    if(!el)return;
    if(!enrolledClocks||!enrolledClocks.length){
      el.innerHTML='<span class="muted" style="font-size:12px">No clocks linked yet</span>';
      return;
    }
    const prev={};
    el.querySelectorAll('input[type=checkbox]').forEach(cb=>{prev[cb.value]=cb.checked;});
    el.innerHTML='';
    enrolledClocks.forEach(c=>{
      const chk=prev.hasOwnProperty(c.mac)?prev[c.mac]:true;
      const lbl=document.createElement('label');
      lbl.className='check';
      lbl.style.minHeight='28px';
      lbl.style.margin='0';
      lbl.innerHTML=`<input type="checkbox" class="clock-target-${g}" value="${c.mac}" ${chk?'checked':''}> ${c.name}`;
      el.appendChild(lbl);
    });
  });
}

function getSelectedTargets(g='msg'){
  const cbs=document.querySelectorAll('.clock-target-'+g+':checked');
  if(!cbs.length) return '';
  const macs=[...cbs].map(cb=>cb.value);
  return (macs.length===enrolledClocks.length)?'all':macs.join(',');
}

// Master Dual-Clock Brightness
async function broadcastBrightness(val){
  if($('level'))$('level').textContent=val;
  if($('quickLevel'))$('quickLevel').textContent=val;
  $('brightness').value=val;
  $('quickBrightness').value=val;
  const targets=getSelectedTargets('bri');
  if(!targets){notice('Please select at least one clock for brightness.',true);return;}
  clearTimeout(brightnessDebounce);
  brightnessDebounce=setTimeout(async()=>{
    try{
      const d=new URLSearchParams({brightness:val,targets:targets});
      await post('/api/gateway/brightness',d);
    }catch(e){notice(e.message,true)}
  },120);
}

$('quickBrightness').oninput=e=>{
  if($('quickLevel'))$('quickLevel').textContent=e.target.value;
  if($('level'))$('level').textContent=e.target.value;
  $('brightness').value=e.target.value;
};
$('quickBrightness').onchange=e=>broadcastBrightness(e.target.value);
document.querySelectorAll('.bri-preset').forEach(b=>{
  b.onclick=()=>broadcastBrightness(b.dataset.val);
});

// Gallery & Animations
async function loadGallery(){
  try{
    const r=await fetch('/api/animation/list',{cache:'no-store'});
    if(!r.ok)return;
    const list=await r.json();
    const grid=$('galleryGrid');grid.innerHTML='';
    list.forEach((slot,idx)=>{
      const slotId=String(idx+1).padStart(2,'0');
      const b=document.createElement('button');b.type='button';b.className='gallery-btn';
      b.id='slotBtn_'+slotId;
      b.innerHTML=`<span class="gallery-id">${slotId}</span><span>${slot.name}</span><span class="gallery-meta">${slot.frameCount} frames</span>`;
      b.onclick=()=>selectSlot(slotId);
      grid.appendChild(b);
    });
    selectSlot(currentAnimSlot);
  }catch(e){}
}

async function selectSlot(id){
  const slotId=String(id).padStart(2,'0');
  currentAnimSlot=slotId;
  document.querySelectorAll('.gallery-btn').forEach(b=>b.classList.remove('active'));
  const btn=$('slotBtn_'+slotId);if(btn)btn.classList.add('active');
  try{
    const r=await fetch('/api/animation/slot?id='+slotId,{cache:'no-store'});
    if(!r.ok)return;
    const text=await r.text();
    $('animSource').value=text;
    const p=parseClientAnim(text);
    $('animPreviewLabel').textContent=`SIMULATED PREVIEW · Slot ${slotId}: ${p.name}`;
    $('animPreviewMeta').textContent=`${p.frames.length} frames · ${p.fps} FPS · ${p.loop?'Loop':'Once'}`;
    renderSimulator(p.frames,p.fps,p.loop);
  }catch(e){renderSimulator([])}
}

$('previewAnimSource').onclick=()=>{
  const res=$('animParseResult');
  try{
    const text=$('animSource').value;
    const p=parseClientAnim(text);
    res.style.display='block';res.style.color='var(--green)';res.textContent=`Valid RETROANIM/1: "${p.name}", ${p.frames.length} frames, ${p.fps} FPS, loop: ${p.loop}`;
    renderSimulator(p.frames,p.fps,p.loop);
  }catch(e){
    res.style.display='block';res.style.color='var(--error)';res.textContent='Validation Error: '+e.message;
  }
};

$('saveAnimSource').onclick=async()=>{
  const b=$('saveAnimSource');b.disabled=true;
  try{
    const text=$('animSource').value;
    const p=parseClientAnim(text);
    const totalBytes=30+p.frames.length*32;
    const buf=new Uint8Array(totalBytes);
    const idStr=String(currentAnimSlot).padStart(2,'0');
    buf[0]=idStr.charCodeAt(0);buf[1]=idStr.charCodeAt(1);
    const nameStr=(p.name||'UNTITLED').substring(0,24);
    for(let i=0;i<nameStr.length;++i)buf[2+i]=nameStr.charCodeAt(i);
    buf[2+nameStr.length]=0;
    buf[26]=(p.frames.length>>8)&0xFF;
    buf[27]=p.fps||2;
    buf[28]=p.loop?1:0;
    buf[29]=p.frames.length&0xFF;

    for(let f=0;f<p.frames.length;++f){
      const frame=p.frames[f];
      for(let r=0;r<8;++r){
        const bits=frame[r]||0;
        const offset=30+(f*32)+(r*4);
        buf[offset+0]=(bits>>0)&0xFF;
        buf[offset+1]=(bits>>8)&0xFF;
        buf[offset+2]=(bits>>16)&0xFF;
        buf[offset+3]=(bits>>24)&0xFF;
      }
    }

    let binary='';
    const chunk=8192;
    for(let i=0;i<buf.length;i+=chunk){
      binary+=String.fromCharCode.apply(null,buf.subarray(i,i+chunk));
    }
    const b64=btoa(binary);

    const d=new URLSearchParams({
      id:currentAnimSlot,
      b64:b64,
      frameCount:String(p.frames.length),
      fps:String(p.fps),
      name:p.name,
      loop:p.loop?'1':'0'
    });
    await post('/api/animation/save',d);
    await loadGallery();
    notice(`Animation saved successfully (${p.frames.length} frames)!`);
  }catch(e){notice(e.message,true)}finally{b.disabled=false}
};

$('playSelectedAnim').onclick=async()=>{
  const targets=getSelectedTargets('anim');
  if(!targets){notice('Please select at least one clock for animation.',true);return;}
  const b=$('playSelectedAnim');b.disabled=true;
  try{
    const d=new URLSearchParams({id:currentAnimSlot,targets:targets});
    await post('/api/gateway/animation',d);
    await status();
  }catch(e){notice(e.message,true)}finally{b.disabled=false}
};

$('stopAnim').onclick=async()=>{
  const targets=getSelectedTargets('anim');
  if(!targets){notice('Please select at least one clock.',true);return;}
  const b=$('stopAnim');b.disabled=true;
  try{
    const d=new URLSearchParams({id:'00',targets:targets});
    await post('/api/gateway/animation',d);
    await status();
  }catch(e){notice(e.message,true)}finally{b.disabled=false}
};

// Gateway Clocks Registry
async function loadClocks(){
  try{
    const r=await fetch('/api/gateway/clocks',{cache:'no-store'});
    if(!r.ok)return;
    const list=await r.json();
    enrolledClocks=list;
    renderClockPickers();

    const cList=$('clockList');if(!cList)return;
    cList.innerHTML='';
    if(!list.length){cList.innerHTML='<p class="muted">No peer clocks enrolled yet. Use "Scan for clocks on LAN" or manual add below.</p>';return;}
    list.forEach(c=>{
      const item=document.createElement('div');item.className='clock-item';
      const badge=c.isLocal?'<span class="badge badge-local">Gateway / Local</span>':(c.online?'<span class="badge badge-online">Online</span>':'<span class="badge badge-offline">Offline</span>');
      const safeName=(c.name||'').replace(/'/g,"\\'");
      item.innerHTML=`<div class="clock-item-info"><strong>${c.name}</strong> <span class="muted">${c.ip||c.hostname} (${c.mac})</span></div>
      <div class="clock-item-actions">${badge}<button type="button" class="clock-open-btn" onclick="renameClock('${c.mac}','${safeName}')">Rename ✎</button>${!c.isLocal?`<button type="button" class="clock-open-btn" onclick="removeClock('${c.mac}')">Remove</button>`:''}<button type="button" class="clock-open-btn primary" onclick="window.open('http://${c.ip||c.hostname}','_blank')">Open UI ↗</button></div>`;
      cList.appendChild(item);
    });
  }catch(e){}
}

window.renameClock=async(mac,oldName)=>{
  const newName=prompt('Enter friendly name for this clock:',oldName);
  if(!newName||!newName.trim()||newName.trim()===oldName)return;
  try{
    await post('/api/gateway/name',new URLSearchParams({mac,name:newName.trim()}));
    await status();
    loadClocks();
  }catch(e){notice(e.message,true)}
};

$('renameThisClock').onclick=async()=>{
  const cur=$('clockFriendlyLabel').textContent||'Prototype 1';
  const newName=prompt('Enter friendly name for this clock (e.g. Prototype 1, Prototype 2, Living Room):',cur);
  if(!newName||!newName.trim()||newName.trim()===cur)return;
  try{
    await post('/api/name',new URLSearchParams({name:newName.trim()}));
    await status();
    loadClocks();
  }catch(e){notice(e.message,true)}
};

window.removeClock=async(mac)=>{
  if(!confirm('Remove this clock from the gateway registry?'))return;
  try{
    const d=new URLSearchParams({mac});
    await post('/api/gateway/remove',d);
    loadClocks();
  }catch(e){notice(e.message,true)}
};

$('scanClocks').onclick=async()=>{
  const b=$('scanClocks');b.disabled=true;notice('Scanning local network for compatible Retro Clocks…');
  try{
    const d=new URLSearchParams();
    const res=await post('/api/gateway/discover',d);
    const box=$('discoveredBox'),list=$('discoveredList');
    list.innerHTML='';
    if(res.discovered&&res.discovered.length){
      box.style.display='block';
      res.discovered.forEach(dev=>{
        const dDiv=document.createElement('div');dDiv.className='clock-item';
        dDiv.innerHTML=`<div><strong>${dev.hostname}</strong> (${dev.ip})</div><button type="button" class="primary" style="padding:6px 10px;font-size:12px" onclick="enrollPeer('${dev.mac}','${dev.hostname}','${dev.ip}')">Enroll Clock ↗</button>`;
        list.appendChild(dDiv);
      });
    }else{
      box.style.display='block';list.innerHTML='<p class="muted">No new un-enrolled clocks discovered. Check power and Wi-Fi, or use manual fallback below.</p>';
    }
  }catch(e){notice(e.message,true)}finally{b.disabled=false}
};

window.enrollPeer=async(mac,host,ip)=>{
  const name=prompt('Enter friendly name for this clock:',host)||host;
  try{
    const d=new URLSearchParams({mac,name,host,ip});
    await post('/api/gateway/enroll',d);
    $('discoveredBox').style.display='none';
    loadClocks();
  }catch(e){notice(e.message,true)}
};

$('refreshClocks').onclick=()=>{loadClocks();notice('Clock status refreshed.');};

$('manualAdd').onclick=async()=>{
  const host=$('manualHost').value.trim();
  const name=$('manualName').value.trim()||host;
  const key=$('manualKey').value.trim();
  if(!host)return notice('Enter clock IP or hostname',true);
  try{
    const d=new URLSearchParams({host,name,key});
    await post('/api/gateway/enroll',d);
    $('manualHost').value='';$('manualName').value='';$('manualKey').value='';
    loadClocks();
  }catch(e){notice(e.message,true)}
};

// Messaging
$('textMessage').onsubmit=async e=>{
  e.preventDefault();const b=e.target.querySelector('button[type=submit]');b.disabled=true;
  try{
    const data=new URLSearchParams(new FormData(e.target));
    data.set('targets',getSelectedTargets('msg'));
    await post('/api/gateway/send',data);
    await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

$('returnClock').onclick=async()=>{
  const b=$('returnClock');b.disabled=true;
  try{
    const d=new URLSearchParams({text:'',mode:'clock',targets:getSelectedTargets('msg')});
    await post('/api/gateway/send',d);
    $('text').value='';await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

// Countdown Presets & Form
document.querySelectorAll('.cd-preset').forEach(btn=>{
  btn.onclick=()=>{
    const name=btn.dataset.name;
    const m=btn.dataset.m;
    const d=btn.dataset.d;
    const msg=btn.dataset.msg;
    if(name)$('cdName').value=name;
    if(m)$('cdMonth').value=m;
    if(d)$('cdDay').value=d;
    if(msg)$('cdExcited').value=msg;
    notice('Loaded ' + name + ' preset');
  };
});

$('countdownForm').onsubmit=async e=>{
  e.preventDefault();const b=e.target.querySelector('button[type=submit]');b.disabled=true;
  try{
    const data=new URLSearchParams(new FormData(e.target));
    data.set('cdEnabled', $('cdEnabled').checked ? '1' : '0');
    data.set('cdReminder', $('cdReminder').checked ? '1' : '0');
    data.set('targets', getSelectedTargets('cd'));
    await post('/api/gateway/countdown', data);
    notice('Countdown settings saved & synced!');
    await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

const broadcastCountdown=async()=>{
  try{
    const data=new URLSearchParams();
    data.set('targets', getSelectedTargets('cd'));
    await post('/api/gateway/countdown/broadcast', data);
    notice('Broadcasting countdown across clocks!');
    await status();
  }catch(err){notice(err.message,true)}
};

if($('cdBroadcastBtn')) $('cdBroadcastBtn').onclick=broadcastCountdown;
if($('cdPreviewTest')) $('cdPreviewTest').onclick=broadcastCountdown;

// Reminders
$('reminder').onsubmit=async e=>{
  e.preventDefault();const b=e.target.querySelector('button[type=submit]');b.disabled=true;
  try{
    const data=new URLSearchParams(new FormData(e.target));
    data.set('reminderEnabled', $('reminderEnabled').checked ? '1' : '0');
    data.set('reminderJump', $('reminderJump').checked ? '1' : '0');
    data.set('targets',getSelectedTargets('reminder'));
    await post('/api/gateway/reminder',data);
    await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

$('reminderTest').onclick=async()=>{
  const b=$('reminderTest');b.disabled=true;
  try{await post('/reminder-test',new URLSearchParams());await status()}catch(err){notice(err.message,true)}finally{b.disabled=false}
};

// Brightness Scheduler Controls
$('bsMode').onchange=()=>{
  const isSolar=$('bsMode').value=='1';
  $('solarOptions').style.display=isSolar?'block':'none';
  $('fixedOptions').style.display=isSolar?'none':'block';
};
$('bsDayBri').oninput=()=>{ $('bsDayBriVal').textContent=$('bsDayBri').value; };
$('bsNightBri').oninput=()=>{ $('bsNightBriVal').textContent=$('bsNightBri').value; };

$('btnDetectLoc').onclick=()=>{
  if(!navigator.geolocation){
    notice('Browser geolocation not supported.',true);
    return;
  }
  notice('Querying device GPS/location...');
  navigator.geolocation.getCurrentPosition(
    pos=>{
      $('bsLat').value=pos.coords.latitude.toFixed(4);
      $('bsLon').value=pos.coords.longitude.toFixed(4);
      notice('Coordinates updated: '+pos.coords.latitude.toFixed(4)+', '+pos.coords.longitude.toFixed(4));
    },
    err=>{ notice('Location query denied: '+err.message,true); }
  );
};

$('brightSchedForm').onsubmit=async e=>{
  e.preventDefault();
  const b=e.target.querySelector('button[type=submit]');b.disabled=true;
  try{
    const data=new URLSearchParams(new FormData(e.target));
    data.set('enabled',$('bsEnabled').checked?'1':'0');
    data.set('reminderJump',$('bsReminderJump').checked?'1':'0');
    data.set('targets',getSelectedTargets('sched'));
    await post('/api/gateway/schedule/brightness',data);
    notice('Brightness schedule saved & synced across clocks!');
    await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

// Display & Wi-Fi
$('brightness').oninput=()=>broadcastBrightness($('brightness').value);
$('zonePreset').onchange=()=>{if($('zonePreset').value!=='custom')$('tz').value=$('zonePreset').value};

$('display').onsubmit=async e=>{
  e.preventDefault();const b=e.target.querySelector('button[type=submit]');b.disabled=true;
  try{
    const data=new URLSearchParams(new FormData(e.target));
    for(const id of ['on','h24','zero','blink','reverse','mx','my']){
      data.set(id, $(id).checked ? '1' : '0');
    }
    data.set('targets',getSelectedTargets('config'));
    const s=await post('/api/gateway/display',data);
    await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

$('wifi').onsubmit=async e=>{
  e.preventDefault();const b=e.target.querySelector('button[type=submit]');b.disabled=true;
  try{
    await post('/wifi',new URLSearchParams(new FormData(e.target)));
    $('password').value='';await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

$('sync').onclick=async()=>{
  const b=$('sync');b.disabled=true;
  try{
    const d=new URLSearchParams({targets:getSelectedTargets('sync')});
    await post('/api/gateway/sync',d);
    notice('Time sync command sent to selected clocks.');
    await status();
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

$('revealKey').onclick=async()=>{
  const b=$('revealKey');b.disabled=true;
  try{
    const s=await post('/integration',new URLSearchParams());
    $('haKey').value=s.key||'';$('haKey').type='text';
  }catch(err){notice(err.message,true)}finally{b.disabled=false}
};

const otaBtn=$('otaBtn'),otaFile=$('otaFile'),otaStatus=$('otaStatus');
if(otaBtn&&otaFile){
  otaBtn.onclick=async()=>{
    if(!otaFile.files||!otaFile.files[0]){
      otaStatus.innerText='Please select a firmware.bin file first.';
      otaStatus.style.color='#f55';
      return;
    }
    const file=otaFile.files[0];
    if(!confirm('Upload and flash '+file.name+' ('+(file.size/1024).toFixed(1)+' KB) via OTA?'))return;
    otaBtn.disabled=true;
    otaStatus.innerText='Flashing '+file.name+' over Wi-Fi... do not power off.';
    otaStatus.style.color='var(--amber)';
    try{
      const fd=new FormData();
      fd.append('file',file,file.name);
      const res=await fetch('/api/update?_token='+encodeURIComponent(token||''),{
        method:'POST',
        body:fd
      });
      const data=await res.json();
      if(res.ok&&data.status==='ok'){
        otaStatus.innerText='Update successful! Clock is rebooting now (10-15s)...';
        otaStatus.style.color='#5f5';
        setTimeout(()=>location.reload(),12000);
      }else{
        otaStatus.innerText='Update failed: '+(data.message||res.statusText);
        otaStatus.style.color='#f55';
        otaBtn.disabled=false;
      }
    }catch(e){
      otaStatus.innerText='Upload complete or clock rebooting: '+e.message;
      otaStatus.style.color='#5f5';
      setTimeout(()=>location.reload(),12000);
    }
  };
}

let lastPrinterData=null;
function syncPrinterTypeFields(){
  const t=Number($('prType')?$('prType').value:0);
  if($('prSerialWrap'))$('prSerialWrap').style.display=(t===4)?'block':'none';
  if($('prKeyLabel'))$('prKeyLabel').textContent=(t===4)?'8-Digit LAN Access Code (Bambu Lab)':(t===2||t===3)?'API Key':'API Key (optional for Moonraker)';
}
function loadPrinterSlot(slotIdx){
  if(!lastPrinterData||!lastPrinterData.slots)return;
  const sl=lastPrinterData.slots[slotIdx]||lastPrinterData.slots[0];
  if(!sl||!$('prType'))return;
  $('prType').value=sl.type;
  if($('prName'))$('prName').value=sl.name||('Printer '+(slotIdx+1));
  $('prHost').value=sl.host||'';
  $('prPort').value=sl.port||7125;
  $('prSerial').value=sl.serial||'';
  $('prKey').value='';
  syncPrinterTypeFields();
}
function updatePrinterUi(p){
  if(!p||!$('prLiveState'))return;
  lastPrinterData=p;
  const slots=(p.slots||[]).filter(x=>x.enabled);
  if(!p.enabled||!slots.length){
    $('prLiveState').textContent='OFF';
    $('prLivePct').textContent='--%';
    $('prLiveMeta').textContent='No printers enabled. Add one below!';
    if($('prList'))$('prList').innerHTML='';
    return;
  }
  const primary=slots.find(x=>x.state==='PRINTING'||x.state==='PAUSED')||slots[0];
  $('prLiveState').textContent=(slots.length>1?(primary.name+': '):'')+(primary.online?primary.state:'OFFLINE')+(p.viewActive?' [ON CLOCK]':'');
  $('prLivePct').textContent=primary.online?(primary.progress+'%'):'--%';
  let meta=primary.typeName+' ('+primary.host+':'+primary.port+')';
  if(primary.online){
    if(primary.remainingMin>=0)meta+=' · ~'+primary.remainingMin+'m left';
    if(primary.filename)meta+=' · '+primary.filename;
  }else if(primary.lastError){
    meta+=' · '+primary.lastError;
  }
  $('prLiveMeta').textContent=meta;
  if($('prList')){
    $('prList').innerHTML=slots.map(x=>{
      const st=x.online?(x.state+' '+x.progress+'%'+(x.remainingMin>=0?' (~'+x.remainingMin+'m)':'')):('OFFLINE'+(x.lastError?' · '+x.lastError:''));
      return `<div style="display:flex;justify-content:space-between;font-size:12px;border-top:1px solid var(--line);padding-top:4px;"><span><strong>${x.name}</strong> <span class="muted">(${x.host}:${x.port})</span></span><span style="color:${x.online?'var(--amber)':'var(--muted)'}">${st}</span></div>`;
    }).join('');
  }
}
function loadPrinterForm(p){
  if(!p||!$('prType'))return;
  lastPrinterData=p;
  const idx=Number($('prSlot')?$('prSlot').value:0);
  loadPrinterSlot(idx);
  $('prPoll').value=p.pollSec||10;
  $('prNotifyStart').checked=!!p.notifyStart;
  $('prNotifyDone').checked=!!p.notifyDone;
  $('prAutoSwitch').checked=!!p.autoSwitch;
  $('prTouchFlip').checked=!!p.touchFlip;
}
if($('prSlot'))$('prSlot').addEventListener('change',()=>loadPrinterSlot(Number($('prSlot').value)));
if($('prType'))$('prType').addEventListener('change',()=>{
  const ports={0:7125,1:7125,2:80,3:80,4:8883,5:9999};
  const t=Number($('prType').value);
  if($('prPort')&&ports[t])$('prPort').value=ports[t];
  syncPrinterTypeFields();
});
if($('printerForm'))$('printerForm').addEventListener('submit',async e=>{
  e.preventDefault();
  const fd=new FormData(e.target);
  fd.append('_token',token||'');
  try{
    const r=await fetch('/api/printer',{method:'POST',body:new URLSearchParams(fd)});
    const p=await r.json();
    updatePrinterUi(p);
    const idx=Number($('prSlot')?$('prSlot').value:0);
    const sl=(p.slots&&p.slots[idx])?p.slots[idx]:null;
    notice(sl&&sl.enabled?(sl.online?(sl.name+' connected: '+sl.state):(sl.name+' saved ('+(sl.lastError||'connecting')+')')):'Printer slot disabled');
  }catch(err){notice('Error saving printer settings',true);}
});
if($('prTestBtn'))$('prTestBtn').addEventListener('click',async ()=>{
  try{
    const slot=$('prSlot')?$('prSlot').value:'0';
    const r=await fetch('/api/printer/test',{method:'POST',body:new URLSearchParams({_token:token||'',slot})});
    const p=await r.json();
    updatePrinterUi(p);
    const sl=(p.slots&&p.slots[Number(slot)])?p.slots[Number(slot)]:null;
    notice(sl&&sl.online?(sl.name+': '+sl.state+' ('+sl.progress+'%)'):('Test failed: '+((sl&&sl.lastError)||'Offline')),!(sl&&sl.online));
  }catch(err){notice('Connection test failed',true);}
});
if($('prToggleView'))$('prToggleView').addEventListener('click',async ()=>{
  try{
    const r=await fetch('/api/printer/toggle',{method:'POST',body:new URLSearchParams({_token:token||''})});
    const p=await r.json();
    updatePrinterUi(p);
    notice(p.viewActive?'Clock switched to Printer View':'Clock returned to Time View');
  }catch(err){notice('Toggle failed',true);}
});
if($('heroFlipPrinter'))$('heroFlipPrinter').addEventListener('click',()=>{if($('prToggleView'))$('prToggleView').click();});
if($('flip180'))$('flip180').addEventListener('change',()=>{
  const flipped=$('flip180').checked;
  $('rotation').value='0';
  $('reverse').checked=!flipped;
  $('mx').checked=!flipped;
  $('my').checked=!flipped;
});

// Live Matrix View & Draggable PiP
let pipClosed=false,pipSizeIdx=1,liveInFlight=false,currentTabId='tab-clock';
const pipSizes=[{label:'S',w:'240px'},{label:'M',w:'340px'},{label:'L',w:'460px'}];
function syncLivePip(tabId){
  currentTabId=tabId||currentTabId;
  const pip=$('livePip'),dock=$('liveDock'),body=$('livePipBody'),wrap=$('liveCanvasWrap'),reopen=$('pipReopenBtn');
  if(!pip||!dock||!body||!wrap)return;
  if(currentTabId==='tab-clock'){
    if(wrap.parentNode!==dock)dock.appendChild(wrap);
    pip.style.display='none';
    if(reopen)reopen.style.display='none';
  }else{
    if(pipClosed){
      pip.style.display='none';
      if(reopen)reopen.style.display='inline-flex';
    }else{
      if(wrap.parentNode!==body)body.appendChild(wrap);
      pip.style.display='block';
      if(reopen)reopen.style.display='none';
    }
  }
}
if($('pipCloseBtn'))$('pipCloseBtn').onclick=()=>{pipClosed=true;syncLivePip(currentTabId);};
if($('pipReopenBtn'))$('pipReopenBtn').onclick=()=>{pipClosed=false;syncLivePip(currentTabId);};
if($('pipDockBtn'))$('pipDockBtn').onclick=()=>{
  const btn=document.querySelector('.tab-btn[data-tab="tab-clock"]');
  if(btn)btn.click();
};
if($('pipSizeBtn'))$('pipSizeBtn').onclick=()=>{
  pipSizeIdx=(pipSizeIdx+1)%pipSizes.length;
  const sz=pipSizes[pipSizeIdx];
  $('livePip').style.width=sz.w;
  $('pipSizeBtn').textContent=sz.label;
};
// Dragging for #livePipHead (mouse + touch)
(function(){
  const head=$('livePipHead'),pip=$('livePip');
  if(!head||!pip)return;
  let dragging=false,ox=0,oy=0;
  head.addEventListener('pointerdown',e=>{
    if(e.target.closest('button'))return;
    dragging=true;
    const r=pip.getBoundingClientRect();
    ox=e.clientX-r.left;oy=e.clientY-r.top;
    pip.style.right='auto';pip.style.bottom='auto';
    pip.style.left=r.left+'px';pip.style.top=r.top+'px';
    head.setPointerCapture(e.pointerId);
  });
  head.addEventListener('pointermove',e=>{
    if(!dragging)return;
    const maxL=Math.max(0,window.innerWidth-pip.offsetWidth);
    const maxT=Math.max(0,window.innerHeight-pip.offsetHeight);
    pip.style.left=Math.min(maxL,Math.max(0,e.clientX-ox))+'px';
    pip.style.top=Math.min(maxT,Math.max(0,e.clientY-oy))+'px';
  });
  const endDrag=()=>{dragging=false;};
  head.addEventListener('pointerup',endDrag);
  head.addEventListener('pointercancel',endDrag);
})();

function drawLiveMatrix(frameArr,isOn,bri){
  const cv=$('liveMatrix');if(!cv)return;
  const ctx=cv.getContext('2d');
  ctx.fillStyle='#050507';
  ctx.fillRect(0,0,cv.width,cv.height);
  const cell=10,r=3.6;
  const alpha=isOn?(0.45+(Math.min(15,Math.max(0,bri||0))/15)*0.55):0;
  for(let y=0;y<8;y++){
    const row=Number(frameArr[y]||0)>>>0;
    for(let x=0;x<32;x++){
      const lit=isOn && ((row&(1<<x))!==0);
      const cx=x*cell+5,cy=y*cell+5;
      ctx.beginPath();
      ctx.arc(cx,cy,r,0,Math.PI*2);
      if(lit){
        ctx.fillStyle=`rgba(255,34,34,${alpha.toFixed(2)})`;
        ctx.shadowColor='#ff1a1a';
        ctx.shadowBlur=6;
        ctx.fill();
        ctx.shadowBlur=0;
      }else{
        ctx.fillStyle='#190808';
        ctx.fill();
      }
    }
  }
}

// --- RetroClock OS Modular Apps Controller ---
let activeAppId='',lastAppsSig='',activePluginId='',installedPluginsCache=[];
function renderAppsMenu(apps,plugins){
  if(plugins)installedPluginsCache=plugins;
  const sig=JSON.stringify({a:(apps||[]).map(a=>[a.id,a.name,a.enabled,!!a.error,!!a.hasUi]),p:(installedPluginsCache||[]).map(p=>[p.id,p.name,p.hasUi])});
  if(activeAppId && currentTabId==='tab-app-view'){
    const cur=(apps||[]).find(a=>a.id===activeAppId);
    if(cur){
      if($('avStatus'))$('avStatus').textContent=cur.status||(cur.enabled?'Running':'Off');
      if($('avError')){
        $('avError').textContent=cur.error||'';
        $('avError').style.display=cur.error?'block':'none';
      }
      if($('avRunBadge')){
        $('avRunBadge').textContent=cur.enabled?'ON':'OFF';
        $('avRunBadge').className='badge '+(cur.enabled?'badge-online':'badge-offline');
      }
    }
  }
  if(sig===lastAppsSig)return;
  lastAppsSig=sig;
  const box=$('appsMenuCustom');if(!box)return;
  const seen=new Set();
  const rows=[];
  (installedPluginsCache||[]).filter(p=>p.hasUi).forEach(p=>{
    seen.add(p.id);
    rows.push(`<button type="button" class="apps-item" data-plugin-id="${p.id}"><span>🧩 ${p.name||p.id}</span><span class="apps-dot" style="color:var(--amber)">UI</span></button>`);
  });
  (apps||[]).filter(a=>!seen.has(a.id)).forEach(a=>{
    rows.push(`<button type="button" class="apps-item" data-app-id="${a.id}"><span>${a.name||a.id}</span><span class="apps-dot" style="color:${a.error?'var(--error)':(a.enabled?'var(--green)':'var(--muted)')}">${a.error?'ERR':(a.enabled?'ON':'OFF')}</span></button>`);
  });
  box.innerHTML=rows.length?rows.join(''):'<div class="muted" style="padding:6px 10px;font-size:11px">No applets installed</div>';
  box.querySelectorAll('[data-plugin-id]').forEach(btn=>{
    btn.onclick=()=>openPluginView(btn.dataset.pluginId);
  });
  box.querySelectorAll('[data-app-id]').forEach(btn=>{
    btn.onclick=()=>openAppView(btn.dataset.appId);
  });
}

function openPluginView(id){
  activePluginId=id;
  const p=(installedPluginsCache||[]).find(x=>x.id===id)||{id,name:id,entry:'index.html',hasLua:false};
  const url='/plugin/'+encodeURIComponent(id)+'/'+(p.entry||'index.html');
  if($('pvBadge'))$('pvBadge').textContent=id.toUpperCase();
  if($('pvTitle'))$('pvTitle').textContent=p.name||id;
  if($('pvNewTabBtn'))$('pvNewTabBtn').href=url;
  if($('pvCfgBtn'))$('pvCfgBtn').style.display=p.hasLua?'inline-flex':'none';
  if($('pvFrame'))$('pvFrame').src=url+'?t='+Date.now();
  pipClosed=false;
  switchToTab('tab-plugin-view',true);
}
if($('pvReloadBtn'))$('pvReloadBtn').onclick=()=>{if($('pvFrame'))$('pvFrame').src=$('pvFrame').src.split('?')[0]+'?t='+Date.now();};
if($('pvCfgBtn'))$('pvCfgBtn').onclick=()=>{if(activePluginId)openAppView(activePluginId);};
if($('pvDelBtn'))$('pvDelBtn').onclick=async ()=>{
  if(!activePluginId||!confirm('Uninstall plugin "'+activePluginId+'"?'))return;
  const r=await fetch('/api/plugins/delete',{method:'POST',body:new URLSearchParams({_token:token||'',id:activePluginId})});
  if(r.ok){notice('Plugin uninstalled');lastAppsSig='';loadPluginsAndMenu();switchToTab('tab-clock',false);}
  else notice('Uninstall failed',true);
};

async function loadPluginsAndMenu(){
  try{
    const r=await fetch('/api/plugins',{cache:'no-store'});
    if(!r.ok)return;
    const d=await r.json();
    renderAppsMenu(d.apps||[],d.plugins||[]);
    const list=$('plInstalledList');
    if(list){
      const pls=d.plugins||[];
      list.innerHTML=pls.length?pls.map(p=>`<div class="clock-item"><div class="clock-item-info"><strong>🧩 ${p.name||p.id}</strong><span class="muted">${p.desc||''} · v${p.version||'1.0'}</span></div><div class="clock-item-actions"><button type="button" class="primary" data-pl-open="${p.id}">Open</button><button type="button" data-pl-del="${p.id}">Remove</button></div></div>`).join(''):'<div class="muted">No packaged plugins installed yet.</div>';
      list.querySelectorAll('[data-pl-open]').forEach(b=>b.onclick=()=>openPluginView(b.dataset.plOpen));
      list.querySelectorAll('[data-pl-del]').forEach(b=>b.onclick=async ()=>{
        if(!confirm('Remove plugin '+b.dataset.plDel+'?'))return;
        await fetch('/api/plugins/delete',{method:'POST',body:new URLSearchParams({_token:token||'',id:b.dataset.plDel})});
        lastAppsSig='';loadPluginsAndMenu();notice('Removed '+b.dataset.plDel);
      });
    }
  }catch(e){}
}

function renderAppDetail(d){
  activeAppId=d.id;
  if($('avIdBadge'))$('avIdBadge').textContent=(d.id||'APP').toUpperCase();
  if($('avTitle'))$('avTitle').textContent=d.name||d.id;
  if($('avDesc'))$('avDesc').textContent=d.desc||'';
  if($('avStatus'))$('avStatus').textContent=d.status||(d.enabled?'Running':'Off');
  if($('avRunBadge')){
    $('avRunBadge').textContent=d.enabled?'ON':'OFF';
    $('avRunBadge').className='badge '+(d.enabled?'badge-online':'badge-offline');
  }
  if($('avOpenUiBtn')){
    $('avOpenUiBtn').style.display=d.hasUi?'inline-flex':'none';
    $('avOpenUiBtn').onclick=()=>openPluginView(d.id);
  }
  if($('avError')){
    $('avError').textContent=d.error||'';
    $('avError').style.display=d.error?'block':'none';
  }
  if($('avLogs')){
    $('avLogs').textContent=d.logs||'';
    $('avLogs').style.display=d.logs?'block':'none';
  }
  if($('avEnabled'))$('avEnabled').checked=!!d.enabled;
  if($('avPinTap'))$('avPinTap').checked=!!d.pinToTap;

  const form=$('avConfigForm'),inputsBox=$('avInputs');
  if(form && inputsBox){
    const ins=d.inputs||[];
    if(!ins.length){form.style.display='none';inputsBox.innerHTML='';}
    else{
      form.style.display='block';
      inputsBox.innerHTML=ins.map(i=>{
        const val=(i.value!==undefined?i.value:i.def)||'';
        if(i.type==='bool'){
          const chk=(val==='1'||val==='true')?'checked':'';
          return `<label class="check"><input type="checkbox" data-key="${i.key}" ${chk}>${i.label}</label>`;
        }
        if(i.type==='select'){
          const opts=(i.options||'').split(',').map(o=>`<option value="${o}" ${o===val?'selected':''}>${o}</option>`).join('');
          return `<div class="field"><label>${i.label}</label><select name="${i.key}">${opts}</select></div>`;
        }
        const t=(i.type==='number'||i.type==='password'||i.type==='time')?i.type:'text';
        return `<div class="field"><label>${i.label}</label><input type="${t}" name="${i.key}" value="${String(val).replace(/"/g,'&quot;')}" spellcheck="false"></div>`;
      }).join('');
    }
  }
}

async function openAppView(id){
  try{
    const r=await fetch('/api/apps/detail?id='+encodeURIComponent(id),{cache:'no-store'});
    const d=await r.json();
    renderAppDetail(d);
    pipClosed=false;
    switchToTab('tab-app-view',true);
  }catch(e){notice('Could not open app',true);}
}

async function loadStarters(){
  try{
    const r=await fetch('/api/apps',{cache:'no-store'});
    const data=await r.json();
    if(data.apps)renderAppsMenu(data.apps);
    const box=$('amStarterList');if(!box)return;
    box.innerHTML=(data.starters||[]).map(s=>`<div class="clock-item"><div class="clock-item-info"><strong>${s.name}</strong><span class="muted">${s.desc}</span></div><div class="clock-item-actions"><button type="button" class="clock-open-btn primary" data-starter="${s.id}">Install / Reset</button></div></div>`).join('');
    box.querySelectorAll('[data-starter]').forEach(btn=>{
      btn.onclick=async ()=>{
        const r2=await fetch('/api/apps/starter',{method:'POST',body:new URLSearchParams({_token:token||'',starter:btn.dataset.starter})});
        if(r2.ok){notice('Starter installed!');lastAppsSig='';status();openAppView(btn.dataset.starter);}
        else notice('Install failed',true);
      };
    });
  }catch(e){}
}

function openAppsManage(prefillId,prefillCode){
  if($('amId'))$('amId').value=prefillId||'';
  if($('amCode')&&prefillCode!==undefined)$('amCode').value=prefillCode;
  if($('amLiveBox'))$('amLiveBox').style.display=prefillId?'block':'none';
  pipClosed=false;
  loadStarters();
  loadPluginsAndMenu();
  switchToTab('tab-apps-manage',true);
  if(prefillId)pollAppLive(prefillId,1500);
}

let amPollTimer=null,liveBoostUntil=0,lastUiMode='clock';
function renderEditorLive(d){
  if(!$('amLiveBox'))return;
  $('amLiveBox').style.display='block';
  if($('amLiveStatus'))$('amLiveStatus').textContent=d.status||(d.enabled?'Running':'Off');
  if($('amLiveBadge')){
    $('amLiveBadge').textContent=d.error?'ERR':(d.enabled?'ON':'OFF');
    $('amLiveBadge').className='badge '+(d.error?'badge-offline':(d.enabled?'badge-online':'badge-offline'));
  }
  if($('amLiveError')){
    $('amLiveError').textContent=d.error||'';
    $('amLiveError').style.display=d.error?'block':'none';
  }
  if($('amLiveLogs')){
    $('amLiveLogs').textContent=d.logs||'';
    $('amLiveLogs').style.display=d.logs?'block':'none';
  }
}
function pollAppLive(id,durationMs){
  if(amPollTimer){clearInterval(amPollTimer);amPollTimer=null;}
  if(!id)return;
  const endAt=Date.now()+(durationMs||9000);
  const run=async ()=>{
    try{
      const r=await fetch('/api/apps/detail?id='+encodeURIComponent(id),{cache:'no-store'});
      if(r.ok){
        const d=await r.json();
        renderEditorLive(d);
        if(activeAppId===id)renderAppDetail(d);
      }
    }catch(e){}
    if(Date.now()>=endAt&&amPollTimer){clearInterval(amPollTimer);amPollTimer=null;}
  };
  run();
  amPollTimer=setInterval(run,350);
}
async function saveEditorCode(andTrigger,andOpen){
  const r=await fetch('/api/apps/save',{method:'POST',body:new URLSearchParams({_token:token||'',id:$('amId').value,code:$('amCode').value})});
  const d=await r.json();
  if(!r.ok){
    renderEditorLive({id:$('amId').value,enabled:false,error:d.message||'Syntax/Save error',status:'Save failed'});
    notice(d.message||'Syntax/Save error',true);
    return;
  }
  $('amId').value=d.id;
  lastAppsSig='';status();
  if(andOpen){notice('Saved applet: '+d.id);openAppView(d.id);return;}
  if(andTrigger){
    pipClosed=false;syncLivePip(currentTabId);
    liveBoostUntil=Date.now()+9000;
    const r2=await fetch('/api/apps/trigger',{method:'POST',body:new URLSearchParams({_token:token||'',id:d.id})});
    const d2=await r2.json();
    if(r2.ok){renderEditorLive(d2);notice('Saved & triggered '+d.id);pollAppLive(d.id,9000);}
    else{renderEditorLive({id:d.id,enabled:false,error:d2.message||'Trigger error',status:'Error'});notice(d2.message||'Trigger error',true);}
  }else{
    notice('Saved applet: '+d.id);
    pollAppLive(d.id,4000);
  }
}

if($('avEnabled'))$('avEnabled').onchange=async ()=>{
  const r=await fetch('/api/apps/toggle',{method:'POST',body:new URLSearchParams({_token:token||'',id:activeAppId,enabled:$('avEnabled').checked?'1':'0'})});
  const d=await r.json();
  if(r.ok){renderAppDetail(d);lastAppsSig='';status();notice(d.enabled?'App enabled':'App disabled');}
  else{notice(d.message||'Error',true);openAppView(activeAppId);}
};
if($('avPinTap'))$('avPinTap').onchange=async ()=>{
  const r=await fetch('/api/apps/toggle',{method:'POST',body:new URLSearchParams({_token:token||'',id:activeAppId,pinToTap:$('avPinTap').checked?'1':'0'})});
  const d=await r.json();
  if(r.ok){renderAppDetail(d);notice(d.pinToTap?'Pinned to GPIO7 Touch Tap':'Unpinned from Touch Tap');}
};
if($('avTriggerBtn'))$('avTriggerBtn').onclick=async ()=>{
  pipClosed=false;syncLivePip(currentTabId);
  liveBoostUntil=Date.now()+9000;
  const r=await fetch('/api/apps/trigger',{method:'POST',body:new URLSearchParams({_token:token||'',id:activeAppId})});
  const d=await r.json();
  if(r.ok){renderAppDetail(d);lastAppsSig='';notice('Triggered '+d.name);pollAppLive(activeAppId,9000);}
  else{notice(d.message||'Trigger error',true);openAppView(activeAppId);}
};
if($('avEditCodeBtn'))$('avEditCodeBtn').onclick=async ()=>{
  const r=await fetch('/api/apps/code?id='+encodeURIComponent(activeAppId),{cache:'no-store'});
  const code=await r.text();
  openAppsManage(activeAppId,code);
};
if($('avDeleteBtn'))$('avDeleteBtn').onclick=async ()=>{
  if(!confirm('Delete applet "'+activeAppId+'"?'))return;
  const r=await fetch('/api/apps/delete',{method:'POST',body:new URLSearchParams({_token:token||'',id:activeAppId})});
  if(r.ok){notice('App deleted');lastAppsSig='';status();switchToTab('tab-clock',false);}
};
if($('avConfigForm'))$('avConfigForm').onsubmit=async e=>{
  e.preventDefault();
  const p=new URLSearchParams({_token:token||'',id:activeAppId});
  $('avInputs').querySelectorAll('input,select').forEach(el=>{
    if(el.type==='checkbox')p.append(el.dataset.key,el.checked?'true':'false');
    else p.append(el.name,el.value);
  });
  const r=await fetch('/api/apps/config',{method:'POST',body:p});
  const d=await r.json();
  if(r.ok){renderAppDetail(d);notice('App settings saved');}
  else notice(d.message||'Config error',true);
};
if($('amSaveForm'))$('amSaveForm').onsubmit=e=>{e.preventDefault();saveEditorCode(false,false);};
if($('amSaveTrigBtn'))$('amSaveTrigBtn').onclick=()=>saveEditorCode(true,false);
if($('amSaveOpenBtn'))$('amSaveOpenBtn').onclick=()=>saveEditorCode(false,true);
if($('amTrigNowBtn'))$('amTrigNowBtn').onclick=async ()=>{
  const id=$('amId').value.trim();
  if(!id){notice('Save applet first so it has an App ID',true);return;}
  pipClosed=false;syncLivePip(currentTabId);
  liveBoostUntil=Date.now()+9000;
  const r=await fetch('/api/apps/trigger',{method:'POST',body:new URLSearchParams({_token:token||'',id})});
  const d=await r.json();
  if(r.ok){renderEditorLive(d);notice('Triggered '+d.name);pollAppLive(id,9000);}
  else notice(d.message||'Trigger error',true);
};
if($('ghFetchBtn'))$('ghFetchBtn').onclick=async ()=>{
  const url=$('ghCatalogUrl').value.trim();
  if(!url){notice('Paste a GitHub catalog.json URL first',true);return;}
  const r=await fetch('/api/catalog/fetch',{method:'POST',body:new URLSearchParams({_token:token||'',url})});
  const txt=await r.text();
  try{
    const cat=JSON.parse(txt);
    const list=$('ghCatalogList');if(!list)return;
    const items=cat.apps||cat.plugins||[];
    list.innerHTML=items.length?items.map(it=>`<div class="clock-item"><div class="clock-item-info"><strong>${it.kind==='lua'?'📜':'🧩'} ${it.name||it.id}</strong><span class="muted">${it.desc||''}</span></div><div class="clock-item-actions"><button type="button" class="primary" data-gh-kind="${it.kind||'plugin'}" data-gh-url="${it.manifest||it.url||''}">Install</button></div></div>`).join(''):'<div class="muted">No items found in catalog.json</div>';
    list.querySelectorAll('[data-gh-url]').forEach(btn=>btn.onclick=async ()=>{
      btn.disabled=true;btn.textContent='Installing...';
      const r2=await fetch('/api/plugins/install',{method:'POST',body:new URLSearchParams({_token:token||'',kind:btn.dataset.ghKind,url:btn.dataset.ghUrl})});
      const d2=await r2.json();
      btn.disabled=false;btn.textContent='Install';
      if(r2.ok){notice('Installed '+d2.id);lastAppsSig='';loadPluginsAndMenu();status();}
      else notice(d2.message||'Install error',true);
    });
  }catch(e){notice('Could not parse catalog JSON',true);}
};
if($('ghInstallUrlBtn'))$('ghInstallUrlBtn').onclick=async ()=>{
  const url=$('ghCatalogUrl').value.trim();
  if(!url){notice('Paste a .lua or manifest.json URL first',true);return;}
  const kind=url.endsWith('.lua')?'lua':'plugin';
  const r=await fetch('/api/plugins/install',{method:'POST',body:new URLSearchParams({_token:token||'',kind,url})});
  const d=await r.json();
  if(r.ok){notice('Installed '+d.id);lastAppsSig='';loadPluginsAndMenu();status();}
  else notice(d.message||'Install error',true);
};
if($('plFolderBtn'))$('plFolderBtn').onclick=async ()=>{
  const inp=$('plFolderInput');
  if(!inp||!inp.files||!inp.files.length){notice('Select a plugin folder first',true);return;}
  const files=[...inp.files];
  const mfile=files.find(f=>f.name==='manifest.json');
  let pid='';
  if(mfile){try{pid=JSON.parse(await mfile.text()).id||'';}catch(e){}}
  if(!pid&&files[0].webkitRelativePath)pid=files[0].webkitRelativePath.split('/')[0];
  pid=pid.toLowerCase().replace(/[^a-z0-9_-]/g,'').slice(0,20);
  if(!pid){notice('Could not determine plugin ID',true);return;}
  const hasLua=files.some(f=>f.name==='app.lua');
  for(let i=0;i<files.length;++i){
    const f=files[i];
    if(f.name.startsWith('.'))continue;
    const rel=f.name;
    if($('plUploadStatus'))$('plUploadStatus').textContent='Uploading '+rel+'...';
    const content=await f.text();
    const r=await fetch('/api/plugins/upload',{method:'POST',body:new URLSearchParams({_token:token||'',id:pid,file:rel,content,finish:(hasLua?rel==='app.lua':i===files.length-1)?'1':'0'})});
    if(!r.ok){const d=await r.json();notice(d.message||'Upload failed: '+rel,true);return;}
  }
  if($('plUploadStatus'))$('plUploadStatus').textContent='Uploaded '+pid+'!';
  lastAppsSig='';await loadPluginsAndMenu();status();notice('Installed folder plugin: '+pid);
};
if($('amCopyAiBtn'))$('amCopyAiBtn').onclick=async ()=>{
  const prompt=`Write a standalone RetroClock OS Lua 5.4 applet (max 6KB, output ONLY Lua code, no home server, no require/io/os.date). Header:\n-- @name My App\n-- @desc Short description\n-- @input key type "Label" "default"  (types: text, number, bool, select "def|opt1,opt2")\n\nHooks (define any needed): onInit(), onTick(), onTrigger(), onTap(pin), onRender(), onBleAdv(dev), onMessage(payload)\nAPIs:\n- app.cfg(key) -> string (tonumber() for numbers, == "true" for bools)\n- app.status(txt), app.pub(str) [volatile RAM state for custom plugin web UIs], app.every(sec), app.everyMs(ms>=50), app.log(txt), app.get(k,def), app.set(k,v)\n- history.push(series, numberVal), history.clear(series) -- PSRAM time-series ring buffer (240 pts) for Tier-2 charts\n- clock.scroll(txt, spdMs?, durSec?) -- omitted/0 durSec scrolls 1 exact full pass; call BEFORE clock.takeDisplay(false) so clock never flashes!\n- clock.show(txt, durSec?), clock.takeDisplay(bool) -- own 32x8 screen via onRender()\n- clock.clear(), clock.pixel(x,y,on) [0..31,0..7], clock.textWidth(txt), clock.drawText(txt [, x [, y]])\n- clock.brightness(0..15), clock.anim(1..16)\n- clock.time() -> {valid, hour, h12, ampm, min, sec, year, month, day, wday, str}\n- gpio.mode(pin,"in"|"out"|"pullup"), gpio.read(pin), gpio.write(pin,0|1), gpio.touch(pin), gpio.tone(pin,hz,ms)\n- net.httpGetAsync(url, cbName) & net.httpPostAsync(url, body, cbName, ct?) -> calls cbName(code,body) without blocking (up to 32KB in PSRAM)\n- net.httpGet(url), net.httpPost(url,body,ct?) -> code,body\n- json.get(str, keyOrPath, afterKey?) -> supports nested paths/arrays e.g. "current.temp_f" or "weather.0.main"\n- ble.enable(bool) -> onBleAdv({mac,name,rssi,mfgHex}) | os.time() & millis()`;
  if($('amAiWrap'))$('amAiWrap').style.display='block';
  if($('amAiBox')){$('amAiBox').value=prompt;$('amAiBox').focus();$('amAiBox').select();}
  let copied=false;
  try{
    if(navigator.clipboard&&navigator.clipboard.writeText){await navigator.clipboard.writeText(prompt);copied=true;}
  }catch(e){}
  if(!copied){
    try{copied=document.execCommand('copy');}catch(e){}
  }
  notice(copied?'AI Prompt Cheat-Sheet copied! Paste into ChatGPT/Gemini/Claude.':'Prompt shown below — press Cmd+C / Ctrl+C to copy.');
};

// --- Multi-Pad Touch Settings ---
function renderTouchPadForm(pads){
  const box=$('touchPadRows');if(!box)return;
  const pins=[[-1,'Off'],[1,'GPIO 1'],[2,'GPIO 2'],[3,'GPIO 3'],[7,'GPIO 7'],[8,'GPIO 8'],[9,'GPIO 9'],[10,'GPIO 10'],[11,'GPIO 11'],[12,'GPIO 12'],[13,'GPIO 13'],[14,'GPIO 14']];
  const acts=[[0,'Auto / Smart'],[1,'Flip Clock ↔ Printer'],[2,'Cycle Brightness'],[3,'Run Pinned Lua App'],[4,'Show URL & IP'],[5,'Toggle Screen On/Off']];
  box.innerHTML=(pads||[]).map(p=>{
    const pinOpts=pins.map(o=>`<option value="${o[0]}" ${o[0]===p.pin?'selected':''}>${o[1]}</option>`).join('');
    const actOpts=acts.map(o=>`<option value="${o[0]}" ${o[0]===p.act?'selected':''}>${o[1]}</option>`).join('');
    return `<div style="display:grid;grid-template-columns:1fr 1fr 1.4fr;gap:8px;align-items:end;border:1px solid var(--line);padding:8px;background:var(--well);">
      <div class="field" style="margin:0"><label style="font-size:11px">Pad ${p.slot+1} Pin</label><select name="p${p.slot}_pin">${pinOpts}</select></div>
      <div class="field" style="margin:0"><label style="font-size:11px">Threshold %</label><input type="number" name="p${p.slot}_sens" min="1" max="25" value="${p.sens||4}"></div>
      <div class="field" style="margin:0"><label style="font-size:11px">Tap Action</label><select name="p${p.slot}_act">${actOpts}</select></div>
    </div>`;
  }).join('');
}
if($('touchForm'))$('touchForm').onsubmit=async e=>{
  e.preventDefault();
  const fd=new FormData(e.target);fd.append('_token',token||'');
  const r=await fetch('/api/touch',{method:'POST',body:new URLSearchParams(fd)});
  const d=await r.json();
  notice(d.message||'Touch saved',!r.ok);
  status();
};
if($('touchCalBtn'))$('touchCalBtn').onclick=async ()=>{
  const r=await fetch('/api/touch/calibrate',{method:'POST',body:new URLSearchParams({_token:token||''})});
  const d=await r.json();
  notice(d.message||'Recalibrated',!r.ok);
  status();
};

async function pollLiveFrame(){
  const visible=!document.hidden && (currentTabId==='tab-clock' || !pipClosed);
  if(visible && !liveInFlight){
    liveInFlight=true;
    try{
      const r=await fetch('/api/frame',{cache:'no-store'});
      if(r.ok){
        const d=await r.json();
        drawLiveMatrix(d.frame||[],d.on,d.bri);
      }
    }catch(e){}
    liveInFlight=false;
  }
  const fast=(Date.now()<liveBoostUntil)||(lastUiMode&&lastUiMode!=='clock');
  setTimeout(pollLiveFrame,fast?65:140);
}
drawLiveMatrix([0,0,0,0,0,0,0,0],false,0);
pollLiveFrame();
loadPluginsAndMenu();
setInterval(status,1000);status();
</script>
</body></html>)HTML";
