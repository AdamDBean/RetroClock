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
input:not([type=checkbox]),select,button,textarea{font:inherit;max-width:100%}
input:not([type=checkbox]),select,textarea{width:100%;padding:9px 11px;border:1px solid var(--line);background:var(--well);color:var(--ink)}
textarea{font-family:monospace;white-space:pre;line-height:1.3;resize:vertical}
input[type=range]{appearance:none;min-height:40px;border:0;background:transparent;padding:0;cursor:pointer;accent-color:var(--amber)}
input[type=range]::-webkit-slider-runnable-track{height:8px;background:var(--well);border:1px solid var(--line)}
input[type=range]::-webkit-slider-thumb{appearance:none;width:22px;height:26px;background:var(--amber);border:2px solid #000;margin-top:-9px}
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
  <button type="button" class="tab-btn" data-tab="tab-messages"><span class="tab-cursor">&nbsp;</span> 2. MESSAGES</button>
  <button type="button" class="tab-btn" data-tab="tab-animations"><span class="tab-cursor">&nbsp;</span> 3. ANIMATIONS</button>
  <button type="button" class="tab-btn" data-tab="tab-reminders"><span class="tab-cursor">&nbsp;</span> 4. REMINDERS &amp; COUNTDOWN</button>
  <button type="button" class="tab-btn" data-tab="tab-gateway"><span class="tab-cursor">&nbsp;</span> 5. GATEWAY</button>
  <button type="button" class="tab-btn" data-tab="tab-config"><span class="tab-cursor">&nbsp;</span> 6. CONFIG</button>
</nav>

<!-- TAB 1: CLOCK & MASTER BRIGHTNESS -->
<div id="tab-clock" class="tab-panel active">
  <section class="card hero" aria-label="Clock status">
    <div class="screen">
      <p class="eyebrow" id="clockLabel">Clock / local time</p>
      <div id="time" class="clock" aria-label="Current clock time">--:--</div>
      <p id="heroModeText" style="margin-top:10px;font-size:12px;color:var(--muted)">Mode: Clock</p>
    </div>
    <div>
      <p class="eyebrow">Connection status</p>
      <p id="network" class="network">Connecting to the clock…</p>
      <p id="addresses" class="network muted"></p>
      <p id="touchReadout" class="network muted" style="margin-top:6px;"></p>
      <div class="target-bar" style="margin:10px 0">
        <span style="font-weight:bold;color:var(--amber)">Sync Targets:</span>
        <span id="clock-pickers-sync" class="clock-pickers-row"></span>
      </div>
      <div style="display:flex;gap:10px;flex-wrap:wrap">
        <button type="button" id="sync" class="primary">Sync time now ↗</button>
        <button type="button" id="renameThisClock">Rename this clock ✎</button>
      </div>
    </div>
  </section>

  <!-- Master Dual-Clock Brightness -->
  <section class="card" aria-label="Master brightness">
    <div class="section-head"><span class="section-id">BRIGHTNESS</span><h2>Dual-Clock Master Intensity</h2></div>
    <p>Adjust brightness across selected clocks. Changes broadcast immediately.</p>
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
    <details><summary>Advanced: display orientation</summary><div class="field"><label for="rotation">Rotate each 8×8 tile</label><select id="rotation" name="rotation"><option value="0">0°</option><option value="1">90° clockwise</option><option value="2">180°</option><option value="3">270° clockwise</option></select></div><label class="check"><input type="checkbox" id="reverse" name="reverse">Reverse tile order</label><label class="check"><input type="checkbox" id="mx" name="mx">Mirror each tile horizontally</label><label class="check"><input type="checkbox" id="my" name="my">Mirror each tile vertically</label></details>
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

<!-- TAB 4: REMINDERS & COUNTDOWN -->
<div id="tab-reminders" class="tab-panel">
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

<!-- TAB 5: GATEWAY & LINKED CLOCKS -->
<div id="tab-gateway" class="tab-panel">
  <section class="card" id="gatewayCard">
    <div class="section-head"><span class="section-id">01</span><h2>Linked Clocks &amp; Gateway</h2></div>
    <p>One unified gateway manages all clocks on your home network. Enrolled clocks are saved in the gateway's hardware memory and survive browser restarts.</p>
    <div class="clock-list" id="clockList"><p class="muted">Loading clock registry…</p></div>
    <div class="message-actions"><button type="button" id="scanClocks" class="primary">Scan for clocks on LAN ↗</button><button type="button" id="refreshClocks">Check status</button></div>
    <div id="discoveredBox" style="display:none;margin-top:16px;background:var(--well);border:1px solid var(--amber);padding:14px"><p style="color:var(--amber);margin:0 0 10px;font-weight:bold">Discovered Clocks on Network:</p><div id="discoveredList"></div></div>
    <details><summary>Manual fallback: Add clock by address</summary>
      <div class="field"><label for="manualHost">Clock address or hostname</label><input id="manualHost" placeholder="192.168.1.112 or retro-clock-4ec0.local" spellcheck="false"></div>
      <div class="field"><label for="manualName">Friendly name</label><input id="manualName" placeholder="e.g. Basement Gaming Room" maxlength="32"></div>
      <div class="field"><label for="manualKey">Integration key (optional if pairing on LAN)</label><input id="manualKey" placeholder="32-character hex key" spellcheck="false"></div>
      <button type="button" id="manualAdd">Add to registry</button>
    </details>
  </section>
</div>

<!-- TAB 6: CONFIG & SETTINGS -->
<div id="tab-config" class="tab-panel">
  <!-- Section 05: Wi-Fi -->
  <section class="card" aria-label="Smoker">
    <div class="section-head"><h2>Smoker</h2></div>
    <a class="button" href="/smoker">Cook graph and clock display settings</a>
  </section>

  <form id="wifi" class="card"><div class="section-head"><span class="section-id">05</span><h2>Wi-Fi network settings</h2></div>
    <p>Connect this clock to your home Wi-Fi network. Credentials are saved in non-volatile flash.</p>
    <div class="field"><label for="ssid">Network name (SSID)</label><input id="ssid" name="ssid" maxlength="32" required placeholder="MyHomeWiFi" autocomplete="off" spellcheck="false"></div>
    <div class="field"><label for="password">Password</label><input id="password" name="password" type="password" maxlength="64" placeholder="Leave empty for open networks" autocomplete="current-password"></div>
    <button type="submit" class="primary">Connect &amp; save Wi-Fi</button>
  </form>

  <!-- Section 06: Home Assistant -->
  <section class="card" id="haCard"><div class="section-head"><span class="section-id">06</span><h2>Home Assistant REST API</h2></div>
    <p>Send messages, animations, and brightness commands via Home Assistant <code>rest_command</code>.</p>
    <div class="field"><label for="haEndpoint">Message Endpoint</label><input id="haEndpoint" readonly spellcheck="false"></div>
    <div class="field"><label for="haAnimEndpoint">Animation Endpoint</label><input id="haAnimEndpoint" readonly spellcheck="false"></div>
    <div class="field"><label for="haKey">Integration API Key</label><input id="haKey" readonly spellcheck="false" placeholder="Tap Reveal key below to view"></div>
    <button type="button" id="revealKey">Reveal integration key</button>
  </section>

  <!-- Section 07: Over-The-Air Firmware Update -->
  <section class="card" id="otaCard"><div class="section-head"><span class="section-id">07</span><h2>Over-The-Air Firmware Update</h2></div>
    <p>Upload a compiled <code>firmware.bin</code> over Wi-Fi without needing a USB cable. The clock verifies the binary before flashing and reboots automatically.</p>
    <div style="display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin:12px 0;">
      <input type="file" id="otaFile" accept=".bin" style="background:var(--bg);color:var(--text);border:1px solid var(--line);padding:7px 10px;border-radius:4px;font-family:inherit;font-size:12px;flex:1;min-width:200px;">
      <button type="button" class="btn" id="otaBtn" style="border-color:var(--amber);color:var(--amber);">Upload &amp; Flash OTA</button>
    </div>
    <div id="otaStatus" style="font-size:12px;color:var(--muted);min-height:18px;"></div>
  </section>
</div>

<footer class="footer"><div>Retro LED Clock · Multi-Clock Gateway v2.0</div><div id="footerStatus">Dual-Clock Ready</div></footer>
</main>

<script>
const $=id=>document.getElementById(id);
let token='',loaded=false,currentAnimSlot='01',simInterval=null,brightnessDebounce=null;

// Navigation Tabs
document.querySelectorAll('.tab-btn').forEach(btn=>{
  btn.onclick=()=>{
    const target=btn.dataset.tab;
    document.querySelectorAll('.tab-btn').forEach(b=>{
      b.classList.remove('active');
      const cur=b.querySelector('.tab-cursor');
      if(cur)cur.innerHTML='&nbsp;';
    });
    btn.classList.add('active');
    const cur=btn.querySelector('.tab-cursor');
    if(cur)cur.textContent='▶';

    document.querySelectorAll('.tab-panel').forEach(p=>p.classList.remove('active'));
    const panel=$(target);
    if(panel)panel.classList.add('active');
  };
});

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
    const s=await r.json();token=s.token;
    $('clockFriendlyLabel').textContent=s.name||'Prototype 1';
    $('clockLabel').textContent=(s.name||'Clock')+' / local time';
    $('time').textContent=s.time;
    $('network').textContent=(s.connected?'Wi-Fi: '+s.ssid:'Wi-Fi disconnected')+'\n'+(s.timeValid?'Clock time set':'Waiting for NTP');
    const localUrl='http://'+s.hostname+'.local';
    const ipUrl=s.ip?('http://'+s.ip):'';
    $('addresses').innerHTML=(s.ip?`URL: <a href="${localUrl}" style="color:var(--amber)">${localUrl}</a> · <a href="${ipUrl}" style="color:var(--ink)">${ipUrl}</a>`:'')+(s.ap?`<br>Setup AP: ${s.apName} (http://192.168.4.1)`:'');
    if($('touchReadout')&&s.touchPin>=0){
      const sign=s.touchPct>=0?'+':'';
      $('touchReadout').textContent=`Touch GPIO${s.touchPin}: ${s.touchRaw} / base ${s.touchBase} (${sign}${s.touchPct}%)`+(s.touchActive?' — TOUCHED!':'');
      $('touchReadout').style.color=s.touchActive?'var(--green)':'var(--muted)';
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

    if(!loaded){
      for(const id of ['brightness','rotation','tz','offset'])$(id).value=s[id];
      for(const id of ['on','h24','zero','blink','reverse','mx','my'])$(id).checked=s[id];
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

setInterval(status,1000);status();
</script>
</body></html>)HTML";
