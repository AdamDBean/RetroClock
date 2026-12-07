#include "AppEngine.h"
#include "PinConfig.h"
#include "TextCore.h"
#include "lua/lua.hpp"

#include <HTTPClient.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <time.h>

namespace AppEngine {

namespace {

HostCallbacks g_host{};
bool g_fsReady = false;
lua_State* g_L = nullptr;

AppMeta g_apps[MAX_APPS];
uint8_t g_appCount = 0;
int g_envRefs[MAX_APPS];
int g_currentApp = -1;
int g_displayOwner = -1;
bool g_wifiUp = false;

// Render context used during onRender()
uint32_t g_renderFrame[8] = {};
uint32_t g_renderTick = 0;
uint8_t (*g_renderGlyph)(uint8_t, uint8_t*) = nullptr;
TextCore::Message g_drawMsg;
String g_drawLastText;

// Thread-safe BLE advertisement ring buffer (pushed from NimBLE task, drained in tick())
portMUX_TYPE g_bleMux = portMUX_INITIALIZER_UNLOCKED;
constexpr uint8_t BLE_QUEUE_CAP = 6;
BleAdvPacket g_bleQ[BLE_QUEUE_CAP];
volatile uint8_t g_bleHead = 0;
volatile uint8_t g_bleTail = 0;

constexpr uint8_t MAX_HISTORY_SERIES = 8;
constexpr uint16_t HISTORY_CAP = 240;

struct HistoryPoint {
  uint32_t ts;
  float val;
};

struct HistorySlot {
  bool used = false;
  String key;
  HistoryPoint* pts = nullptr;
  uint16_t count = 0;
  uint16_t head = 0;
};
HistorySlot g_hist[MAX_HISTORY_SERIES];

HistorySlot* findOrAllocHistory(const String& key, bool create) {
  int freeIdx = -1;
  for (int i = 0; i < MAX_HISTORY_SERIES; ++i) {
    if (g_hist[i].used && g_hist[i].key == key) return &g_hist[i];
    if (!g_hist[i].used && freeIdx < 0) freeIdx = i;
  }
  if (!create || freeIdx < 0) return nullptr;
  HistorySlot& sl = g_hist[freeIdx];
  if (!sl.pts) {
    sl.pts = (HistoryPoint*)(psramFound() ? ps_malloc(HISTORY_CAP * sizeof(HistoryPoint))
                                          : malloc(HISTORY_CAP * sizeof(HistoryPoint)));
    if (!sl.pts) return nullptr;
  }
  sl.used = true;
  sl.key = key;
  sl.count = 0;
  sl.head = 0;
  return &sl;
}

bool isValidRelPath(const String& rel) {
  if (!rel.length() || rel.length() > 64) return false;
  if (rel.startsWith("/") || rel.indexOf("..") >= 0 || rel.indexOf('\\') >= 0) return false;
  for (size_t i = 0; i < rel.length(); ++i) {
    char c = rel[i];
    if (!(isalnum(c) || c == '_' || c == '-' || c == '.' || c == '/')) return false;
  }
  return true;
}

bool ensurePluginDir(const String& id) {
  if (!g_fsReady || !id.length()) return false;
  if (!LittleFS.exists("/plugins")) LittleFS.mkdir("/plugins");
  String p = "/plugins/" + id;
  if (!LittleFS.exists(p)) return LittleFS.mkdir(p);
  return true;
}

// Non-blocking background HTTP GET/POST job
struct AsyncHttpJob {
  volatile bool active = false;
  volatile bool done = false;
  int appIdx = -1;
  String appId;
  String url;
  String method;
  String postBody;
  String contentType;
  String cbName;
  int code = -1;
  String body;
};
AsyncHttpJob g_asyncHttp;

struct StarterDef {
  const char* id;
  const char* name;
  const char* desc;
  const char* code;
};

const char STARTER_WEATHER[] PROGMEM = R"LUA(-- @name Weather Ticker
-- @desc Scrolls current local temperature & wind from Open-Meteo (no API key needed)
-- @input lat text "Latitude" "42.54"
-- @input lon text "Longitude" "-71.49"
-- @input unit select "Units" "fahrenheit|fahrenheit,celsius"
-- @input mins number "Update Every (min)" "15"

function onInit()
  app.every(math.max(1, tonumber(app.cfg("mins")) or 15) * 60)
  app.status("Ready (tap Run or wait for schedule)")
end

function fetchWeather()
  local lat = app.cfg("lat")
  local lon = app.cfg("lon")
  local unit = app.cfg("unit")
  local url = "https://api.open-meteo.com/v1/forecast?latitude=" .. lat .. "&longitude=" .. lon .. "&current=temperature_2m,wind_speed_10m&temperature_unit=" .. unit
  local code, body = net.httpGet(url)
  if code ~= 200 or not body then
    app.status("HTTP error: " .. tostring(code))
    return
  end
  local temp = tonumber(json.get(body, "temperature_2m", "current"))
  local wind = tonumber(json.get(body, "wind_speed_10m", "current"))
  if temp then
    local deg = (unit == "celsius") and "C" or "F"
    local msg = "TEMP " .. tostring(math.floor(temp + 0.5)) .. deg
    if wind then msg = msg .. " WIND " .. tostring(math.floor(wind + 0.5)) end
    app.status(msg)
    clock.scroll(msg, 40)
  else
    app.status("Parse error")
  end
end

function onTick() fetchWeather() end
function onTrigger() fetchWeather() end
function onTap() fetchWeather() end
)LUA";

const char STARTER_POMODORO[] PROGMEM = R"LUA(-- @name Pomodoro Timer
-- @desc 25m focus / 5m break timer with optional piezo buzzer & touch tap start/pause
-- @input workMin number "Focus Minutes" "25"
-- @input breakMin number "Break Minutes" "5"
-- @input buzzPin number "Buzzer GPIO (-1 off)" "-1"

local running = false
local isBreak = false
local secsLeft = 1500
local lastSec = 0

function onInit()
  secsLeft = (tonumber(app.cfg("workMin")) or 25) * 60
  app.every(1)
  app.status("Paused (tap Trigger or Touch to start)")
end

local function beep(freq, ms)
  local p = tonumber(app.cfg("buzzPin")) or -1
  if p >= 0 then gpio.tone(p, freq, ms) end
end

function onTrigger()
  running = not running
  clock.takeDisplay(running)
  beep(running and 880 or 440, 80)
  app.status(running and "Running" or "Paused")
end

function onTap() onTrigger() end

function onTick()
  if not running then return end
  secsLeft = secsLeft - 1
  if secsLeft <= 0 then
    isBreak = not isBreak
    secsLeft = (tonumber(app.cfg(isBreak and "breakMin" or "workMin")) or 5) * 60
    beep(isBreak and 1046 or 784, 300)
    clock.scroll(isBreak and "BREAK TIME!" or "BACK TO WORK!", 40)
  end
  local m = math.floor(secsLeft / 60)
  local s = secsLeft % 60
  app.status((isBreak and "BREAK " or "FOCUS ") .. string.format("%02d:%02d", m, s))
end

function onRender()
  local m = math.floor(secsLeft / 60)
  local s = secsLeft % 60
  clock.drawText(string.format("%02d:%02d", m, s))
end
)LUA";

const char STARTER_HOLIDAY[] PROGMEM = R"LUA(-- @name Custom Countdown
-- @desc Scroll a custom days-remaining countdown on tap or interval
-- @input title text "Event Name" "VACATION"
-- @input month number "Month (1-12)" "12"
-- @input day number "Day (1-31)" "25"
-- @input mins number "Auto-Scroll Every (min, 0=manual)" "60"

function onInit()
  local m = tonumber(app.cfg("mins")) or 0
  app.every(m > 0 and m * 60 or 0)
  app.status("Configured for " .. app.cfg("title"))
end

local function calcAndShow()
  local t = clock.time()
  if not t.valid then
    app.status("Waiting for NTP time")
    return
  end
  local tm = tonumber(app.cfg("month")) or 12
  local td = tonumber(app.cfg("day")) or 25
  local yr = t.year
  local target = os.time({year=yr, month=tm, day=td, hour=0})
  local today = os.time({year=t.year, month=t.month, day=t.day, hour=0})
  if target < today then
    target = os.time({year=yr+1, month=tm, day=td, hour=0})
  end
  local days = math.floor((target - today) / 86400 + 0.5)
  local msg = (days == 0) and ("TODAY: " .. app.cfg("title") .. "!!") or (tostring(days) .. " DAYS TO " .. app.cfg("title"))
  app.status(msg)
  clock.scroll(msg, 40)
end

function onTick() calcAndShow() end
function onTrigger() calcAndShow() end
function onTap() calcAndShow() end
)LUA";

const char STARTER_BLE[] PROGMEM = R"LUA(-- @name BLE / TempSpike Radar
-- @desc Listens for nearby BLE advertisements (great starter for TempSpike/Govee/SwitchBot)
-- @input filter text "Name Filter (blank=strongest)" "TP"

local bestRssi = -999
local bestLine = "Scanning BLE..."

function onInit()
  ble.enable(true)
  app.every(5)
  app.status("Listening for BLE advertisements...")
end

function onBleAdv(dev)
  local f = string.upper(app.cfg("filter") or "")
  local n = string.upper(dev.name or "")
  if f ~= "" and not string.find(n, f, 1, true) then return end
  if dev.rssi > bestRssi or f ~= "" then
    bestRssi = dev.rssi
    bestLine = (dev.name ~= "" and dev.name or dev.mac) .. " (" .. dev.rssi .. "dBm) mfg:" .. dev.mfgHex
    app.status(bestLine)
  end
end

function onTick()
  bestRssi = -999
end

function onTrigger()
  clock.scroll(bestLine, 40)
end
)LUA";

const StarterDef STARTERS[] = {
  {"weather", "Weather Ticker", "Current local temp & wind via Open-Meteo", STARTER_WEATHER},
  {"pomodoro", "Pomodoro Timer", "25/5 focus timer with Touch Tap & optional buzzer", STARTER_POMODORO},
  {"holiday", "Custom Countdown", "Days-remaining ticker for any date", STARTER_HOLIDAY},
  {"ble_radar", "BLE / TempSpike Radar", "Inspect nearby BLE advertisements & payloads", STARTER_BLE}
};
constexpr size_t STARTER_COUNT = sizeof(STARTERS) / sizeof(STARTERS[0]);

// --- Helpers ---
String sanitizeId(const String& raw) {
  String out;
  for (size_t i = 0; i < raw.length() && out.length() < 20; ++i) {
    char c = raw[i];
    if (c >= 'A' && c <= 'Z') c = char(c + ('a' - 'A'));
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_') out += c;
    else if (c == '-' || c == ' ') out += '_';
  }
  while (out.startsWith("_")) out.remove(0, 1);
  while (out.endsWith("_")) out.remove(out.length() - 1);
  return out.length() ? out : String("app");
}

String escJson(const String& in) {
  String out = "\"";
  for (size_t i = 0; i < in.length(); ++i) {
    char c = in[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\r') {}
    else if (c >= 32 && c <= 126) out += c;
  }
  out += "\"";
  return out;
}

int findAppIndex(const String& id) {
  for (uint8_t i = 0; i < g_appCount; ++i) {
    if (g_apps[i].id == id) return i;
  }
  return -1;
}

void appendAppLog(int idx, const String& msg) {
  if (idx < 0 || idx >= g_appCount) return;
  AppMeta& m = g_apps[idx];
  String next = m.logLines;
  if (next.length()) next += "\n";
  next += msg;
  // Keep only last 6 lines
  int lines = 0;
  int cut = -1;
  for (int i = int(next.length()) - 1; i >= 0; --i) {
    if (next[i] == '\n') {
      ++lines;
      if (lines >= 6) { cut = i + 1; break; }
    }
  }
  if (cut > 0) next = next.substring(cut);
  m.logLines = next;
}

String stripQuotes(String s) {
  s.trim();
  if (s.length() >= 2 && s[0] == '"' && s[s.length() - 1] == '"') {
    return s.substring(1, s.length() - 1);
  }
  return s;
}

void parseHeaderMetadata(AppMeta& meta, const String& code) {
  meta.name = meta.id;
  meta.desc = "";
  meta.inputCount = 0;

  int pos = 0;
  while (pos < (int)code.length()) {
    int eol = code.indexOf('\n', pos);
    if (eol < 0) eol = code.length();
    String line = code.substring(pos, eol);
    pos = eol + 1;
    line.trim();
    if (!line.startsWith("--")) {
      if (line.length() > 0) break;
      continue;
    }
    String rest = line.substring(2);
    rest.trim();
    if (rest.startsWith("@name ")) {
      meta.name = rest.substring(6);
      meta.name.trim();
    } else if (rest.startsWith("@desc ")) {
      meta.desc = rest.substring(6);
      meta.desc.trim();
    } else if (rest.startsWith("@input ") && meta.inputCount < MAX_INPUTS) {
      // @input key type "Label" "Default"
      String s = rest.substring(7);
      s.trim();
      int sp1 = s.indexOf(' ');
      if (sp1 < 0) continue;
      String key = s.substring(0, sp1);
      s = s.substring(sp1 + 1);
      s.trim();
      int sp2 = s.indexOf(' ');
      if (sp2 < 0) continue;
      String type = s.substring(0, sp2);
      s = s.substring(sp2 + 1);
      s.trim();

      // Extract quoted label & default
      String label = key, defRaw = "";
      int q1 = s.indexOf('"');
      if (q1 >= 0) {
        int q2 = s.indexOf('"', q1 + 1);
        if (q2 > q1) {
          label = s.substring(q1 + 1, q2);
          String tail = s.substring(q2 + 1);
          defRaw = stripQuotes(tail);
        }
      }
      InputDef& in = meta.inputs[meta.inputCount++];
      in.key = key;
      in.type = type;
      in.label = label;
      if (type == "select") {
        int bar = defRaw.indexOf('|');
        if (bar >= 0) {
          in.defVal = defRaw.substring(0, bar);
          in.options = defRaw.substring(bar + 1);
        } else {
          in.defVal = defRaw;
          in.options = defRaw;
        }
      } else {
        in.defVal = defRaw;
        in.options = "";
      }
    }
  }
}

String readFileStr(const String& path) {
  if (!g_fsReady || !LittleFS.exists(path)) return "";
  File f = LittleFS.open(path, "r");
  if (!f) return "";
  String out;
  out.reserve(min<size_t>(f.size(), 16384));
  while (f.available() && out.length() < 16384) out += char(f.read());
  f.close();
  return out;
}

bool writeFileStr(const String& path, const String& content) {
  if (!g_fsReady) return false;
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  size_t w = f.write((const uint8_t*)content.c_str(), content.length());
  f.close();
  return w == content.length();
}

void saveIndex() {
  if (!g_fsReady) return;
  LittleFS.mkdir("/apps");
  String out;
  for (uint8_t i = 0; i < g_appCount; ++i) {
    out += g_apps[i].id + "|" + (g_apps[i].enabled ? "1" : "0") + "|" + (g_apps[i].pinToTap ? "1" : "0") + "\n";
  }
  writeFileStr("/apps/index.txt", out);
}

String getCfgValue(const String& id, const String& key, const String& defVal) {
  String raw = readFileStr("/apps/" + id + ".cfg");
  int pos = 0;
  while (pos < (int)raw.length()) {
    int eol = raw.indexOf('\n', pos);
    if (eol < 0) eol = raw.length();
    String line = raw.substring(pos, eol);
    pos = eol + 1;
    int eq = line.indexOf('=');
    if (eq > 0 && line.substring(0, eq) == key) {
      return line.substring(eq + 1);
    }
  }
  return defVal;
}

String getKvValue(const String& id, const String& key, const String& defVal) {
  String raw = readFileStr("/apps/" + id + ".kv");
  int pos = 0;
  while (pos < (int)raw.length()) {
    int eol = raw.indexOf('\n', pos);
    if (eol < 0) eol = raw.length();
    String line = raw.substring(pos, eol);
    pos = eol + 1;
    int eq = line.indexOf('=');
    if (eq > 0 && line.substring(0, eq) == key) {
      return line.substring(eq + 1);
    }
  }
  return defVal;
}

void setKvValue(const String& id, const String& key, const String& val) {
  String raw = readFileStr("/apps/" + id + ".kv");
  String out;
  bool replaced = false;
  int pos = 0;
  while (pos < (int)raw.length()) {
    int eol = raw.indexOf('\n', pos);
    if (eol < 0) eol = raw.length();
    String line = raw.substring(pos, eol);
    pos = eol + 1;
    if (!line.length()) continue;
    int eq = line.indexOf('=');
    if (eq > 0 && line.substring(0, eq) == key) {
      out += key + "=" + val + "\n";
      replaced = true;
    } else {
      out += line + "\n";
    }
  }
  if (!replaced) out += key + "=" + val + "\n";
  writeFileStr("/apps/" + id + ".kv", out);
}

// --- Lua Sandbox & Bindings ---
void instructionHook(lua_State* L, lua_Debug*) {
  luaL_error(L, "Script timeout (instruction limit)");
}

bool isSafeGpio(int pin) {
  if (pin == DISPLAY_DIN || pin == DISPLAY_CS || pin == DISPLAY_CLK) return false;
#if CONFIG_IDF_TARGET_ESP32S3
  if (pin == 19 || pin == 20 || (pin >= 22 && pin <= 37) || pin < 0 || pin > 48) return false;
#else
  if ((pin >= 6 && pin <= 11) || pin < 0 || pin > 39) return false;
#endif
  return true;
}

int l_print(lua_State* L) {
  int n = lua_gettop(L);
  String line;
  for (int i = 1; i <= n; ++i) {
    if (i > 1) line += " ";
    size_t len = 0;
    const char* s = luaL_tolstring(L, i, &len);
    if (s) line += String(s);
    lua_pop(L, 1);
  }
  if (g_currentApp >= 0) appendAppLog(g_currentApp, line);
  return 0;
}

int l_millis(lua_State* L) {
  lua_pushinteger(L, lua_Integer(millis()));
  return 1;
}

int l_app_cfg(lua_State* L) {
  if (g_currentApp < 0) { lua_pushstring(L, ""); return 1; }
  const char* key = luaL_checkstring(L, 1);
  const AppMeta& m = g_apps[g_currentApp];
  String defVal = "";
  for (uint8_t i = 0; i < m.inputCount; ++i) {
    if (m.inputs[i].key == key) { defVal = m.inputs[i].defVal; break; }
  }
  String v = getCfgValue(m.id, key, defVal);
  lua_pushstring(L, v.c_str());
  return 1;
}

int l_app_status(lua_State* L) {
  if (g_currentApp < 0) return 0;
  const char* txt = luaL_optstring(L, 1, "");
  String s(txt);
  if (s.length() > 160) s = s.substring(0, 160);
  g_apps[g_currentApp].statusText = s;
  return 0;
}

int l_app_every(lua_State* L) {
  if (g_currentApp < 0) return 0;
  lua_Integer sec = luaL_checkinteger(L, 1);
  g_apps[g_currentApp].everyMs = sec > 0 ? uint32_t(sec) * 1000U : 0;
  return 0;
}

int l_app_everyMs(lua_State* L) {
  if (g_currentApp < 0) return 0;
  lua_Integer ms = luaL_checkinteger(L, 1);
  g_apps[g_currentApp].everyMs = ms > 0 ? uint32_t(max<lua_Integer>(50, ms)) : 0;
  return 0;
}

int l_app_log(lua_State* L) {
  if (g_currentApp < 0) return 0;
  appendAppLog(g_currentApp, String(luaL_optstring(L, 1, "")));
  return 0;
}

int l_app_get(lua_State* L) {
  if (g_currentApp < 0) { lua_pushnil(L); return 1; }
  const char* k = luaL_checkstring(L, 1);
  const char* def = luaL_optstring(L, 2, "");
  String v = getKvValue(g_apps[g_currentApp].id, k, def);
  lua_pushstring(L, v.c_str());
  return 1;
}

int l_app_set(lua_State* L) {
  if (g_currentApp < 0) return 0;
  const char* k = luaL_checkstring(L, 1);
  const char* v = luaL_optstring(L, 2, "");
  setKvValue(g_apps[g_currentApp].id, k, v);
  return 0;
}

int l_app_pub(lua_State* L) {
  if (g_currentApp < 0) return 0;
  const char* v = luaL_optstring(L, 1, "");
  String s(v);
  if (s.length() > 2048) s = s.substring(0, 2048);
  g_apps[g_currentApp].pubState = s;
  return 0;
}

int l_history_push(lua_State* L) {
  if (g_currentApp < 0) return 0;
  const char* series = luaL_checkstring(L, 1);
  float val = float(luaL_checknumber(L, 2));
  String key = g_apps[g_currentApp].id + ":" + String(series);
  HistorySlot* sl = findOrAllocHistory(key, true);
  if (!sl) return 0;
  time_t nowEpoch = time(nullptr);
  uint32_t ts = (nowEpoch >= 1704067200) ? uint32_t(nowEpoch) : uint32_t(millis() / 1000UL);
  sl->pts[sl->head] = {ts, val};
  sl->head = (sl->head + 1) % HISTORY_CAP;
  if (sl->count < HISTORY_CAP) ++sl->count;
  return 0;
}

int l_history_clear(lua_State* L) {
  if (g_currentApp < 0) return 0;
  const char* series = luaL_checkstring(L, 1);
  String key = g_apps[g_currentApp].id + ":" + String(series);
  HistorySlot* sl = findOrAllocHistory(key, false);
  if (sl) {
    sl->count = 0;
    sl->head = 0;
  }
  return 0;
}

int l_clock_scroll(lua_State* L) {
  const char* txt = luaL_checkstring(L, 1);
  uint16_t spd = uint16_t(constrain(luaL_optinteger(L, 2, 40), 20, 200));
  uint16_t dur = uint16_t(constrain(luaL_optinteger(L, 3, 0), 0, 300));
  if (g_host.scrollText) g_host.scrollText(txt, spd, dur);
  return 0;
}

int l_clock_show(lua_State* L) {
  const char* txt = luaL_checkstring(L, 1);
  uint16_t dur = uint16_t(constrain(luaL_optinteger(L, 2, 6), 1, 300));
  if (g_host.showText) g_host.showText(txt, dur);
  return 0;
}

int l_clock_takeDisplay(lua_State* L) {
  bool take = lua_toboolean(L, 1);
  if (take && g_currentApp >= 0) {
    g_displayOwner = g_currentApp;
    g_apps[g_currentApp].wantsDisplay = true;
  } else if (!take && g_currentApp >= 0) {
    g_apps[g_currentApp].wantsDisplay = false;
    if (g_displayOwner == g_currentApp) {
      g_displayOwner = -1;
      if (g_host.onDisplayRelease) g_host.onDisplayRelease();
    }
  }
  return 0;
}

int l_clock_clear(lua_State* L) {
  memset(g_renderFrame, 0, sizeof(g_renderFrame));
  return 0;
}

int l_clock_pixel(lua_State* L) {
  int x = luaL_checkinteger(L, 1);
  int y = luaL_checkinteger(L, 2);
  bool on = lua_isnone(L, 3) ? true : lua_toboolean(L, 3);
  if (x >= 0 && x < 32 && y >= 0 && y < 8) {
    if (on) g_renderFrame[y] |= (uint32_t(1) << x);
    else g_renderFrame[y] &= ~(uint32_t(1) << x);
  }
  return 0;
}

int l_clock_textWidth(lua_State* L) {
  const char* txt = luaL_checkstring(L, 1);
  uint8_t (*gl)(uint8_t, uint8_t*) = g_renderGlyph ? g_renderGlyph : g_host.glyph;
  if (!gl) { lua_pushinteger(L, 0); return 1; }
  int width = 0;
  size_t len = strlen(txt);
  for (size_t i = 0; i < len && i < TextCore::MAX_TEXT; ++i) {
    uint8_t data[8] = {};
    uint8_t n = gl(uint8_t(txt[i]), data);
    if (n > 8) n = 8;
    if (!n) n = 1;
    if (i > 0) ++width;
    width += n;
  }
  lua_pushinteger(L, width);
  return 1;
}

int l_clock_drawText(lua_State* L) {
  const char* txt = luaL_checkstring(L, 1);
  uint8_t (*gl)(uint8_t, uint8_t*) = g_renderGlyph ? g_renderGlyph : g_host.glyph;
  if (!gl) return 0;
  if (lua_gettop(L) >= 2 && lua_isnumber(L, 2)) {
    int curX = luaL_checkinteger(L, 2);
    int startY = luaL_optinteger(L, 3, 0);
    size_t len = strlen(txt);
    for (size_t i = 0; i < len && i < TextCore::MAX_TEXT; ++i) {
      if (i > 0) ++curX;
      uint8_t data[8] = {};
      uint8_t n = gl(uint8_t(txt[i]), data);
      if (n > 8) n = 8;
      if (!n) { data[0] = 0; n = 1; }
      for (uint8_t c = 0; c < n; ++c) {
        int dstX = curX + int(c);
        if (dstX >= 0 && dstX < 32) {
          for (int sy = 0; sy < 8; ++sy) {
            int dstY = startY + sy;
            if (dstY >= 0 && dstY < 8 && (data[c] & (1U << sy))) {
              g_renderFrame[dstY] |= (uint32_t(1) << dstX);
            }
          }
        }
      }
      curX += n;
    }
    return 0;
  }
  uint16_t spd = uint16_t(constrain(luaL_optinteger(L, 2, 45), 20, 200));
  String next(txt);
  if (next != g_drawLastText || !g_drawMsg.active) {
    g_drawLastText = next;
    g_drawMsg.start(next.c_str(), next.length(), g_renderTick, spd, 0, gl);
  }
  g_drawMsg.frame(g_renderFrame, g_renderTick);
  return 0;
}

int l_clock_brightness(lua_State* L) {
  if (lua_gettop(L) >= 1 && !lua_isnil(L, 1)) {
    uint8_t b = uint8_t(constrain(luaL_checkinteger(L, 1), 0, 15));
    if (g_host.setBrightness) g_host.setBrightness(b);
  }
  lua_pushinteger(L, g_host.getBrightness ? g_host.getBrightness() : 0);
  return 1;
}

int l_clock_anim(lua_State* L) {
  int slot = constrain(luaL_checkinteger(L, 1), 1, 16);
  if (g_host.playAnim) g_host.playAnim(uint8_t(slot));
  return 0;
}

int l_clock_time(lua_State* L) {
  struct tm lt{};
  bool valid = false;
  if (g_host.getTime) g_host.getTime(lt, valid);
  lua_newtable(L);
  lua_pushboolean(L, valid); lua_setfield(L, -2, "valid");
  lua_pushinteger(L, lt.tm_hour); lua_setfield(L, -2, "hour");
  int h12 = lt.tm_hour % 12; if (h12 == 0) h12 = 12;
  lua_pushinteger(L, h12); lua_setfield(L, -2, "h12");
  lua_pushstring(L, lt.tm_hour < 12 ? "AM" : "PM"); lua_setfield(L, -2, "ampm");
  lua_pushinteger(L, lt.tm_min); lua_setfield(L, -2, "min");
  lua_pushinteger(L, lt.tm_sec); lua_setfield(L, -2, "sec");
  lua_pushinteger(L, lt.tm_year + 1900); lua_setfield(L, -2, "year");
  lua_pushinteger(L, lt.tm_mon + 1); lua_setfield(L, -2, "month");
  lua_pushinteger(L, lt.tm_mday); lua_setfield(L, -2, "day");
  lua_pushinteger(L, lt.tm_wday); lua_setfield(L, -2, "wday");
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d:%02d", lt.tm_hour, lt.tm_min, lt.tm_sec);
  lua_pushstring(L, buf); lua_setfield(L, -2, "str");
  return 1;
}

int l_gpio_mode(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  if (!isSafeGpio(pin)) return luaL_error(L, "Protected GPIO %d", pin);
  const char* m = luaL_checkstring(L, 2);
  if (strcmp(m, "out") == 0 || strcmp(m, "output") == 0) pinMode(pin, OUTPUT);
  else if (strcmp(m, "pullup") == 0 || strcmp(m, "input_pullup") == 0) pinMode(pin, INPUT_PULLUP);
  else pinMode(pin, INPUT);
  return 0;
}

int l_gpio_read(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  if (!isSafeGpio(pin)) return luaL_error(L, "Protected GPIO %d", pin);
  lua_pushinteger(L, digitalRead(pin));
  return 1;
}

int l_gpio_write(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  if (!isSafeGpio(pin)) return luaL_error(L, "Protected GPIO %d", pin);
  int val = luaL_checkinteger(L, 2);
  digitalWrite(pin, val ? HIGH : LOW);
  return 0;
}

int l_gpio_touch(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  if (!isSafeGpio(pin)) return luaL_error(L, "Protected GPIO %d", pin);
  lua_pushinteger(L, lua_Integer(touchRead(pin)));
  return 1;
}

int l_gpio_tone(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  if (!isSafeGpio(pin)) return luaL_error(L, "Protected GPIO %d", pin);
  int freq = constrain(luaL_checkinteger(L, 2), 50, 10000);
  int dur = constrain(luaL_optinteger(L, 3, 150), 10, 2000);
  tone(pin, freq, dur);
  return 0;
}

int l_gpio_noTone(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  if (!isSafeGpio(pin)) return luaL_error(L, "Protected GPIO %d", pin);
  noTone(pin);
  return 0;
}

int executeHttpRequest(const String& url, const String& method, const String& payload, const String& contentType,
                       int timeoutMs, int connectMs, String& outBody, size_t maxBytes) {
  HTTPClient http;
  http.setTimeout(timeoutMs);
  http.setConnectTimeout(connectMs);
  int code = -1;
  outBody = "";
  auto runClient = [&](WiFiClient& client) {
    if (http.begin(client, url)) {
      if (method == "POST") {
        http.addHeader("Content-Type", contentType.length() ? contentType : String("application/json"));
        code = http.POST(payload);
      } else {
        code = http.GET();
      }
      if (code > 0) outBody = http.getString();
      http.end();
    }
  };
  if (url.startsWith("https://")) {
    WiFiClientSecure tls;
    tls.setInsecure();
    runClient(tls);
  } else {
    WiFiClient tcp;
    runClient(tcp);
  }
  if (outBody.length() > maxBytes) outBody = outBody.substring(0, maxBytes);
  return code;
}

int l_net_httpGet(lua_State* L) {
  const char* urlStr = luaL_checkstring(L, 1);
  if (!g_wifiUp) {
    lua_pushinteger(L, -1);
    lua_pushstring(L, "Wi-Fi disconnected");
    return 2;
  }
  String body;
  int code = executeHttpRequest(String(urlStr), "GET", "", "", 1500, 1200, body, 4096);
  lua_pushinteger(L, code);
  lua_pushlstring(L, body.c_str(), body.length());
  return 2;
}

void asyncHttpTask(void*) {
  String body;
  const size_t cap = psramFound() ? 32768 : 8192;
  int code = executeHttpRequest(g_asyncHttp.url, g_asyncHttp.method, g_asyncHttp.postBody,
                                g_asyncHttp.contentType, 4500, 2500, body, cap);
  g_asyncHttp.code = code;
  g_asyncHttp.body = body;
  g_asyncHttp.done = true;
  vTaskDelete(nullptr);
}

bool launchAsyncHttp(const String& url, const String& method, const String& payload,
                     const String& ct, const String& cbName) {
  if (g_currentApp < 0 || !g_wifiUp || g_asyncHttp.active) return false;
  g_asyncHttp.active = true;
  g_asyncHttp.done = false;
  g_asyncHttp.appIdx = g_currentApp;
  g_asyncHttp.appId = g_apps[g_currentApp].id;
  g_asyncHttp.url = url;
  g_asyncHttp.method = method;
  g_asyncHttp.postBody = payload;
  g_asyncHttp.contentType = ct;
  g_asyncHttp.cbName = cbName;
  g_asyncHttp.code = -1;
  g_asyncHttp.body = "";
  if (xTaskCreate(asyncHttpTask, "lua-http", 12288, nullptr, 1, nullptr) != pdPASS) {
    g_asyncHttp.active = false;
    return false;
  }
  return true;
}

int l_net_httpGetAsync(lua_State* L) {
  const char* urlStr = luaL_checkstring(L, 1);
  const char* cbStr = luaL_checkstring(L, 2);
  lua_pushboolean(L, launchAsyncHttp(String(urlStr), "GET", "", "", String(cbStr)) ? 1 : 0);
  return 1;
}

int l_net_httpPostAsync(lua_State* L) {
  const char* urlStr = luaL_checkstring(L, 1);
  const char* payload = luaL_optstring(L, 2, "");
  const char* cbStr = luaL_checkstring(L, 3);
  const char* ct = luaL_optstring(L, 4, "application/json");
  lua_pushboolean(L, launchAsyncHttp(String(urlStr), "POST", String(payload), String(ct), String(cbStr)) ? 1 : 0);
  return 1;
}

int l_net_httpPost(lua_State* L) {
  const char* urlStr = luaL_checkstring(L, 1);
  const char* payload = luaL_optstring(L, 2, "");
  const char* ct = luaL_optstring(L, 3, "application/json");
  if (!g_wifiUp) {
    lua_pushinteger(L, -1);
    lua_pushstring(L, "Wi-Fi disconnected");
    return 2;
  }
  String body;
  int code = executeHttpRequest(String(urlStr), "POST", String(payload), String(ct), 1500, 1200, body, 4096);
  lua_pushinteger(L, code);
  lua_pushlstring(L, body.c_str(), body.length());
  return 2;
}

namespace {

int skipJsonWs(const char* s, int p, int n) {
  while (p < n && (s[p] == ' ' || s[p] == '\t' || s[p] == '\n' || s[p] == '\r')) ++p;
  return p;
}

int readJsonStrEnd(const char* s, int p, int n, String* out) {
  if (p >= n || s[p] != '"') return -1;
  ++p;
  while (p < n) {
    if (s[p] == '\\' && p + 1 < n) {
      char esc = s[p + 1];
      if (out) {
        if (esc == 'n') *out += '\n';
        else if (esc == 'r') *out += '\r';
        else if (esc == 't') *out += '\t';
        else *out += esc;
      }
      p += 2;
      continue;
    }
    if (s[p] == '"') return p + 1;
    if (out) *out += s[p];
    ++p;
  }
  return n;
}

int skipJsonValue(const char* s, int p, int n) {
  p = skipJsonWs(s, p, n);
  if (p >= n) return n;
  if (s[p] == '"') return readJsonStrEnd(s, p, n, nullptr);
  if (s[p] == '{' || s[p] == '[') {
    char openCh = s[p], closeCh = (openCh == '{') ? '}' : ']';
    int depth = 1;
    ++p;
    while (p < n && depth > 0) {
      if (s[p] == '"') {
        p = readJsonStrEnd(s, p, n, nullptr);
        if (p < 0) return n;
        continue;
      }
      if (s[p] == openCh) ++depth;
      else if (s[p] == closeCh) --depth;
      ++p;
    }
    return p;
  }
  while (p < n && s[p] != ',' && s[p] != '}' && s[p] != ']' &&
         s[p] != ' ' && s[p] != '\t' && s[p] != '\n' && s[p] != '\r') ++p;
  return p;
}

int findJsonChild(const char* s, int p, int n, const String& seg) {
  p = skipJsonWs(s, p, n);
  if (p >= n) return -1;
  if (s[p] == '{') {
    ++p;
    while (p < n) {
      p = skipJsonWs(s, p, n);
      if (p >= n || s[p] == '}') return -1;
      if (s[p] == ',') { ++p; continue; }
      if (s[p] != '"') return -1;
      String k;
      int next = readJsonStrEnd(s, p, n, &k);
      if (next < 0) return -1;
      p = skipJsonWs(s, next, n);
      if (p >= n || s[p] != ':') return -1;
      p = skipJsonWs(s, p + 1, n);
      if (k == seg) return p;
      p = skipJsonValue(s, p, n);
    }
  } else if (s[p] == '[') {
    for (size_t i = 0; i < seg.length(); ++i) {
      if (!isDigit(seg[i])) return -1;
    }
    if (!seg.length()) return -1;
    int target = seg.toInt(), idx = 0;
    ++p;
    while (p < n) {
      p = skipJsonWs(s, p, n);
      if (p >= n || s[p] == ']') return -1;
      if (s[p] == ',') { ++p; continue; }
      if (idx == target) return p;
      p = skipJsonValue(s, p, n);
      ++idx;
    }
  }
  return -1;
}

int pushJsonValueAt(lua_State* L, const char* s, int p, int n) {
  p = skipJsonWs(s, p, n);
  if (p >= n) { lua_pushnil(L); return 1; }
  if (s[p] == '"') {
    String val;
    int next = readJsonStrEnd(s, p, n, &val);
    if (next < 0) { lua_pushnil(L); return 1; }
    lua_pushlstring(L, val.c_str(), val.length());
    return 1;
  }
  if (strncmp(s + p, "true", 4) == 0) { lua_pushboolean(L, 1); return 1; }
  if (strncmp(s + p, "false", 5) == 0) { lua_pushboolean(L, 0); return 1; }
  if (strncmp(s + p, "null", 4) == 0) { lua_pushnil(L); return 1; }
  int end = skipJsonValue(s, p, n);
  if (end <= p) { lua_pushnil(L); return 1; }
  lua_pushlstring(L, s + p, size_t(end - p));
  return 1;
}

} // namespace

int l_json_get(lua_State* L) {
  size_t rawLen = 0;
  const char* raw = luaL_checklstring(L, 1, &rawLen);
  const char* key = luaL_checkstring(L, 2);
  const char* after = luaL_optstring(L, 3, nullptr);
  int n = int(rawLen);

  // Dot-separated path lookup (e.g. "current.temp_f" or "weather.0.description")
  if (strchr(key, '.') != nullptr) {
    int p = 0;
    if (after && after[0]) {
      String aPat = String("\"") + after + "\":";
      const char* found = strstr(raw, aPat.c_str());
      if (found) p = int(found - raw) + aPat.length();
    }
    String path(key);
    int start = 0;
    while (start <= int(path.length())) {
      int dot = path.indexOf('.', start);
      String seg = (dot < 0) ? path.substring(start) : path.substring(start, dot);
      p = findJsonChild(raw, p, n, seg);
      if (p < 0) { lua_pushnil(L); return 1; }
      if (dot < 0) break;
      start = dot + 1;
    }
    return pushJsonValueAt(L, raw, p, n);
  }

  // Legacy single-key lookup (anywhere in JSON, optionally after afterKey)
  String body(raw);
  int startPos = 0;
  if (after && after[0]) {
    String aPat = String("\"") + after + "\":";
    int ak = body.indexOf(aPat);
    if (ak >= 0) startPos = ak + aPat.length();
  }
  String pat = String("\"") + key + "\"";
  int k = body.indexOf(pat, startPos);
  while (k >= 0) {
    int colon = skipJsonWs(raw, k + int(pat.length()), n);
    if (colon < n && raw[colon] == ':') {
      return pushJsonValueAt(L, raw, colon + 1, n);
    }
    k = body.indexOf(pat, k + int(pat.length()));
  }
  lua_pushnil(L);
  return 1;
}

int l_ble_enable(lua_State* L) {
  if (g_currentApp >= 0) {
    g_apps[g_currentApp].wantsBle = lua_toboolean(L, 1);
  }
  return 0;
}

void registerModule(lua_State* L, const char* name, const luaL_Reg* funcs) {
  lua_newtable(L);
  luaL_setfuncs(L, funcs, 0);
  lua_setglobal(L, name);
}

void initLuaVm() {
  if (g_L) return;
  g_L = luaL_newstate();
  if (!g_L) return;

  // Open only safe standard libraries (omit io, os, package, debug)
  luaL_requiref(g_L, "_G", luaopen_base, 1); lua_pop(g_L, 1);
  luaL_requiref(g_L, LUA_STRLIBNAME, luaopen_string, 1); lua_pop(g_L, 1);
  luaL_requiref(g_L, LUA_TABLIBNAME, luaopen_table, 1); lua_pop(g_L, 1);
  luaL_requiref(g_L, LUA_MATHLIBNAME, luaopen_math, 1); lua_pop(g_L, 1);
  luaL_requiref(g_L, LUA_UTF8LIBNAME, luaopen_utf8, 1); lua_pop(g_L, 1);

  // Provide minimal os.time for date countdown math only (no os.execute)
  lua_newtable(g_L);
  lua_pushcfunction(g_L, [](lua_State* L) -> int {
    if (lua_istable(L, 1)) {
      struct tm t{};
      lua_getfield(L, 1, "year"); t.tm_year = luaL_optinteger(L, -1, 2026) - 1900; lua_pop(L, 1);
      lua_getfield(L, 1, "month"); t.tm_mon = luaL_optinteger(L, -1, 1) - 1; lua_pop(L, 1);
      lua_getfield(L, 1, "day"); t.tm_mday = luaL_optinteger(L, -1, 1); lua_pop(L, 1);
      lua_getfield(L, 1, "hour"); t.tm_hour = luaL_optinteger(L, -1, 0); lua_pop(L, 1);
      lua_pushinteger(L, lua_Integer(mktime(&t)));
      return 1;
    }
    lua_pushinteger(L, lua_Integer(time(nullptr)));
    return 1;
  });
  lua_setfield(g_L, -2, "time");
  lua_setglobal(g_L, "os");

  lua_pushcfunction(g_L, l_print); lua_setglobal(g_L, "print");
  lua_pushcfunction(g_L, l_millis); lua_setglobal(g_L, "millis");

  static const luaL_Reg appFuncs[] = {
    {"cfg", l_app_cfg}, {"status", l_app_status}, {"every", l_app_every},
    {"everyMs", l_app_everyMs}, {"log", l_app_log}, {"get", l_app_get},
    {"set", l_app_set}, {"pub", l_app_pub}, {nullptr, nullptr}
  };
  static const luaL_Reg historyFuncs[] = {
    {"push", l_history_push}, {"clear", l_history_clear}, {nullptr, nullptr}
  };
  static const luaL_Reg clockFuncs[] = {
    {"scroll", l_clock_scroll}, {"show", l_clock_show}, {"takeDisplay", l_clock_takeDisplay},
    {"clear", l_clock_clear}, {"pixel", l_clock_pixel}, {"drawText", l_clock_drawText},
    {"textWidth", l_clock_textWidth}, {"brightness", l_clock_brightness}, {"time", l_clock_time},
    {"anim", l_clock_anim}, {nullptr, nullptr}
  };
  static const luaL_Reg gpioFuncs[] = {
    {"mode", l_gpio_mode}, {"read", l_gpio_read}, {"write", l_gpio_write},
    {"touch", l_gpio_touch}, {"tone", l_gpio_tone}, {"noTone", l_gpio_noTone}, {nullptr, nullptr}
  };
  static const luaL_Reg netFuncs[] = {
    {"httpGet", l_net_httpGet}, {"httpGetAsync", l_net_httpGetAsync},
    {"httpPost", l_net_httpPost}, {"httpPostAsync", l_net_httpPostAsync}, {nullptr, nullptr}
  };
  static const luaL_Reg jsonFuncs[] = {
    {"get", l_json_get}, {nullptr, nullptr}
  };
  static const luaL_Reg bleFuncs[] = {
    {"enable", l_ble_enable}, {nullptr, nullptr}
  };

  registerModule(g_L, "app", appFuncs);
  registerModule(g_L, "clock", clockFuncs);
  registerModule(g_L, "gpio", gpioFuncs);
  registerModule(g_L, "net", netFuncs);
  registerModule(g_L, "json", jsonFuncs);
  registerModule(g_L, "ble", bleFuncs);
  registerModule(g_L, "history", historyFuncs);

  for (uint8_t i = 0; i < MAX_APPS; ++i) g_envRefs[i] = LUA_NOREF;
}

void unloadAppEnv(int idx) {
  if (idx < 0 || idx >= MAX_APPS) return;
  if (g_L && g_envRefs[idx] != LUA_NOREF) {
    luaL_unref(g_L, LUA_REGISTRYINDEX, g_envRefs[idx]);
    g_envRefs[idx] = LUA_NOREF;
  }
  g_apps[idx].wantsDisplay = false;
  g_apps[idx].wantsBle = false;
  g_apps[idx].everyMs = 0;
  if (g_displayOwner == idx) {
    g_displayOwner = -1;
    if (g_host.onDisplayRelease) g_host.onDisplayRelease();
  }
}

bool callAppFunc(int idx, const char* fnName, int nargs = 0) {
  if (!g_L || idx < 0 || idx >= g_appCount || g_envRefs[idx] == LUA_NOREF) {
    if (nargs > 0) lua_pop(g_L, nargs);
    return true;
  }
  lua_rawgeti(g_L, LUA_REGISTRYINDEX, g_envRefs[idx]);
  lua_getfield(g_L, -1, fnName);
  lua_remove(g_L, -2); // remove env table
  if (!lua_isfunction(g_L, -1)) {
    lua_pop(g_L, 1 + nargs);
    return true;
  }
  if (nargs > 0) lua_insert(g_L, -(nargs + 1)); // place function below args

  int prevApp = g_currentApp;
  g_currentApp = idx;
  lua_sethook(g_L, instructionHook, LUA_MASKCOUNT, 80000);
  int err = lua_pcall(g_L, nargs, 0, 0);
  lua_sethook(g_L, nullptr, 0, 0);
  g_currentApp = prevApp;

  if (err != LUA_OK) {
    String errMsg = lua_tostring(g_L, -1) ? String(lua_tostring(g_L, -1)) : String("Runtime error");
    lua_pop(g_L, 1);
    g_apps[idx].lastError = errMsg;
    g_apps[idx].enabled = false;
    unloadAppEnv(idx);
    saveIndex();
    return false;
  }
  return true;
}

bool loadAppVm(int idx) {
  if (idx < 0 || idx >= g_appCount) return false;
  unloadAppEnv(idx);
  AppMeta& m = g_apps[idx];
  m.lastError = "";
  if (!m.enabled) return true;

  initLuaVm();
  if (!g_L) { m.lastError = "Lua VM out of memory"; m.enabled = false; return false; }

  String code = readFileStr("/apps/" + m.id + ".lua");
  if (!code.length()) { m.lastError = "Empty script"; m.enabled = false; return false; }

  // Create isolated environment table with __index = _G
  lua_newtable(g_L);
  lua_newtable(g_L);
  lua_pushglobaltable(g_L);
  lua_setfield(g_L, -2, "__index");
  lua_setmetatable(g_L, -2);
  int envRef = luaL_ref(g_L, LUA_REGISTRYINDEX);
  g_envRefs[idx] = envRef;

  int loadErr = luaL_loadbuffer(g_L, code.c_str(), code.length(), m.id.c_str());
  if (loadErr != LUA_OK) {
    m.lastError = lua_tostring(g_L, -1) ? String(lua_tostring(g_L, -1)) : String("Syntax error");
    lua_pop(g_L, 1);
    m.enabled = false;
    unloadAppEnv(idx);
    saveIndex();
    return false;
  }

  // Bind _ENV upvalue [1] of chunk to this app's sandbox table
  lua_rawgeti(g_L, LUA_REGISTRYINDEX, envRef);
  lua_setupvalue(g_L, -2, 1);

  int prevApp = g_currentApp;
  g_currentApp = idx;
  lua_sethook(g_L, instructionHook, LUA_MASKCOUNT, 80000);
  int runErr = lua_pcall(g_L, 0, 0, 0);
  lua_sethook(g_L, nullptr, 0, 0);
  g_currentApp = prevApp;

  if (runErr != LUA_OK) {
    m.lastError = lua_tostring(g_L, -1) ? String(lua_tostring(g_L, -1)) : String("Init error");
    lua_pop(g_L, 1);
    m.enabled = false;
    unloadAppEnv(idx);
    saveIndex();
    return false;
  }

  m.lastTickMs = millis();
  return callAppFunc(idx, "onInit");
}

void seedStartersIfMissing() {
  if (!g_fsReady) return;
  if (LittleFS.exists("/apps/index.txt")) return;
  LittleFS.mkdir("/apps");
  for (size_t i = 0; i < STARTER_COUNT && g_appCount < MAX_APPS; ++i) {
    String code = FPSTR(STARTERS[i].code);
    String path = String("/apps/") + STARTERS[i].id + ".lua";
    writeFileStr(path, code);
    AppMeta& m = g_apps[g_appCount++];
    m.id = STARTERS[i].id;
    m.enabled = false;
    m.pinToTap = false;
    parseHeaderMetadata(m, code);
  }
  saveIndex();
}

void loadAllFromFs() {
  g_appCount = 0;
  if (!g_fsReady) return;
  seedStartersIfMissing();
  g_appCount = 0;
  bool deduped = false;
  String idx = readFileStr("/apps/index.txt");
  int pos = 0;
  while (pos < (int)idx.length() && g_appCount < MAX_APPS) {
    int eol = idx.indexOf('\n', pos);
    if (eol < 0) eol = idx.length();
    String line = idx.substring(pos, eol);
    pos = eol + 1;
    line.trim();
    if (!line.length()) continue;
    int p1 = line.indexOf('|');
    int p2 = (p1 >= 0) ? line.indexOf('|', p1 + 1) : -1;
    String id = (p1 >= 0) ? line.substring(0, p1) : line;
    if (findAppIndex(id) >= 0) { deduped = true; continue; }
    bool en = (p1 >= 0 && p2 > p1) ? (line.substring(p1 + 1, p2) == "1") : false;
    bool tap = (p2 >= 0) ? (line.substring(p2 + 1) == "1") : false;

    String code = readFileStr("/apps/" + id + ".lua");
    if (!code.length()) continue;
    AppMeta& m = g_apps[g_appCount++];
    m.id = id;
    m.enabled = en;
    m.pinToTap = tap;
    parseHeaderMetadata(m, code);
  }
  if (deduped) saveIndex();
  for (uint8_t i = 0; i < g_appCount; ++i) {
    if (g_apps[i].enabled) loadAppVm(i);
  }
}

} // namespace

void begin(bool fsMounted, const HostCallbacks& host) {
  g_fsReady = fsMounted;
  g_host = host;
  loadAllFromFs();
}

void tick(uint32_t nowMs, bool wifiConnected) {
  g_wifiUp = wifiConnected;

  // Deliver completed async HTTP request on main thread
  if (g_asyncHttp.active && g_asyncHttp.done) {
    int idx = findAppIndex(g_asyncHttp.appId);
    String cb = g_asyncHttp.cbName;
    int code = g_asyncHttp.code;
    String body = g_asyncHttp.body;
    g_asyncHttp.active = false;
    g_asyncHttp.done = false;
    g_asyncHttp.body = "";
    if (idx >= 0 && g_apps[idx].enabled && g_L && g_envRefs[idx] != LUA_NOREF) {
      lua_pushinteger(g_L, code);
      lua_pushlstring(g_L, body.c_str(), body.length());
      callAppFunc(idx, cb.c_str(), 2);
    }
  }

  // Drain BLE advertisement queue safely on main loop
  while (true) {
    BleAdvPacket pkt{};
    bool got = false;
    portENTER_CRITICAL(&g_bleMux);
    if (g_bleTail != g_bleHead) {
      pkt = g_bleQ[g_bleTail];
      g_bleTail = (g_bleTail + 1) % BLE_QUEUE_CAP;
      got = true;
    }
    portEXIT_CRITICAL(&g_bleMux);
    if (!got) break;

    for (uint8_t i = 0; i < g_appCount; ++i) {
      if (g_apps[i].enabled && g_apps[i].wantsBle && g_L && g_envRefs[i] != LUA_NOREF) {
        lua_newtable(g_L);
        lua_pushstring(g_L, pkt.mac); lua_setfield(g_L, -2, "mac");
        lua_pushstring(g_L, pkt.name); lua_setfield(g_L, -2, "name");
        lua_pushinteger(g_L, pkt.rssi); lua_setfield(g_L, -2, "rssi");
        lua_pushstring(g_L, pkt.mfgHex); lua_setfield(g_L, -2, "mfgHex");
        callAppFunc(i, "onBleAdv", 1);
      }
    }
  }

  // Periodic onTick callbacks
  for (uint8_t i = 0; i < g_appCount; ++i) {
    AppMeta& m = g_apps[i];
    if (!m.enabled || m.everyMs == 0) continue;
    if (uint32_t(nowMs - m.lastTickMs) >= m.everyMs) {
      m.lastTickMs = nowMs;
      callAppFunc(i, "onTick");
    }
  }
}

bool handleTouchTap(int pin) {
  bool handled = false;
  for (uint8_t i = 0; i < g_appCount; ++i) {
    if (g_apps[i].enabled && g_apps[i].pinToTap) {
      if (pin >= 0 && g_L) {
        lua_pushinteger(g_L, pin);
        callAppFunc(i, "onTap", 1);
      } else {
        callAppFunc(i, "onTap");
      }
      handled = true;
    }
  }
  return handled;
}

bool wantsBleScan() {
  for (uint8_t i = 0; i < g_appCount; ++i) {
    if (g_apps[i].enabled && g_apps[i].wantsBle) return true;
  }
  return false;
}

void pushBleAdv(const char* mac, const char* name, int8_t rssi, const uint8_t* mfg, size_t mfgLen) {
  if (!wantsBleScan()) return;
  BleAdvPacket pkt{};
  strncpy(pkt.mac, mac ? mac : "", sizeof(pkt.mac) - 1);
  strncpy(pkt.name, name ? name : "", sizeof(pkt.name) - 1);
  pkt.rssi = rssi;
  size_t copyLen = min<size_t>(mfgLen, 32);
  for (size_t i = 0; i < copyLen; ++i) {
    snprintf(pkt.mfgHex + i * 2, 3, "%02X", mfg[i]);
  }
  portENTER_CRITICAL(&g_bleMux);
  uint8_t nextHead = (g_bleHead + 1) % BLE_QUEUE_CAP;
  if (nextHead != g_bleTail) {
    g_bleQ[g_bleHead] = pkt;
    g_bleHead = nextHead;
  }
  portEXIT_CRITICAL(&g_bleMux);
}

bool displayActive() {
  return g_displayOwner >= 0 && g_displayOwner < g_appCount && g_apps[g_displayOwner].enabled && g_apps[g_displayOwner].wantsDisplay;
}

void renderDisplay(uint32_t frame[8], uint32_t tick, uint8_t (*glyph)(uint8_t, uint8_t*)) {
  if (!displayActive()) return;
  memset(g_renderFrame, 0, sizeof(g_renderFrame));
  g_renderTick = tick;
  g_renderGlyph = glyph;
  callAppFunc(g_displayOwner, "onRender");
  memcpy(frame, g_renderFrame, sizeof(g_renderFrame));
}

String listJson() {
  String s = "[";
  for (uint8_t i = 0; i < g_appCount; ++i) {
    if (i > 0) s += ",";
    const AppMeta& m = g_apps[i];
    s += "{";
    s += "\"id\":" + escJson(m.id);
    s += ",\"name\":" + escJson(m.name);
    s += ",\"desc\":" + escJson(m.desc);
    s += ",\"enabled\":" + String(m.enabled ? "true" : "false");
    s += ",\"pinToTap\":" + String(m.pinToTap ? "true" : "false");
    s += ",\"wantsDisplay\":" + String(m.wantsDisplay ? "true" : "false");
    s += ",\"wantsBle\":" + String(m.wantsBle ? "true" : "false");
    s += ",\"hasUi\":" + String((g_fsReady && LittleFS.exists("/plugins/" + m.id + "/index.html")) ? "true" : "false");
    s += ",\"status\":" + escJson(m.statusText);
    s += ",\"error\":" + escJson(m.lastError);
    s += "}";
  }
  s += "]";
  return s;
}

String detailJson(const String& id) {
  int idx = findAppIndex(id);
  if (idx < 0) return "{}";
  const AppMeta& m = g_apps[idx];
  String s = "{";
  s += "\"id\":" + escJson(m.id);
  s += ",\"name\":" + escJson(m.name);
  s += ",\"desc\":" + escJson(m.desc);
  s += ",\"enabled\":" + String(m.enabled ? "true" : "false");
  s += ",\"pinToTap\":" + String(m.pinToTap ? "true" : "false");
  s += ",\"wantsDisplay\":" + String(m.wantsDisplay ? "true" : "false");
  s += ",\"wantsBle\":" + String(m.wantsBle ? "true" : "false");
  s += ",\"everySec\":" + String(m.everyMs / 1000U);
  s += ",\"hasUi\":" + String((g_fsReady && LittleFS.exists("/plugins/" + m.id + "/index.html")) ? "true" : "false");
  s += ",\"status\":" + escJson(m.statusText);
  s += ",\"pub\":" + escJson(m.pubState);
  s += ",\"error\":" + escJson(m.lastError);
  s += ",\"logs\":" + escJson(m.logLines);
  s += ",\"inputs\":[";
  for (uint8_t i = 0; i < m.inputCount; ++i) {
    if (i > 0) s += ",";
    const InputDef& in = m.inputs[i];
    String val = getCfgValue(m.id, in.key, in.defVal);
    s += "{";
    s += "\"key\":" + escJson(in.key);
    s += ",\"type\":" + escJson(in.type);
    s += ",\"label\":" + escJson(in.label);
    s += ",\"def\":" + escJson(in.defVal);
    s += ",\"options\":" + escJson(in.options);
    s += ",\"value\":" + escJson(val);
    s += "}";
  }
  s += "]}";
  return s;
}

String getCode(const String& id) {
  return readFileStr("/apps/" + id + ".lua");
}

bool saveAppCode(const String& requestedId, const String& code, String& outId, String& outErr) {
  if (!g_fsReady) { outErr = "LittleFS unavailable"; return false; }
  if (!code.length() || code.length() > 6000) { outErr = "Code must be 1–6000 bytes"; return false; }

  AppMeta temp;
  temp.id = requestedId.length() ? sanitizeId(requestedId) : "";
  parseHeaderMetadata(temp, code);
  if (!temp.id.length()) temp.id = sanitizeId(temp.name);
  outId = temp.id;

  int idx = findAppIndex(outId);
  if (idx < 0) {
    if (g_appCount >= MAX_APPS) { outErr = "Max 8 apps reached"; return false; }
    idx = g_appCount++;
    g_apps[idx].id = outId;
    g_apps[idx].enabled = true;
    g_apps[idx].pinToTap = false;
  }
  parseHeaderMetadata(g_apps[idx], code);
  if (!writeFileStr("/apps/" + outId + ".lua", code)) {
    outErr = "Could not write script";
    return false;
  }
  saveIndex();
  if (g_apps[idx].enabled) {
    if (!loadAppVm(idx)) {
      outErr = g_apps[idx].lastError;
      return false;
    }
  }
  return true;
}

bool saveAppConfig(const String& id, const String& pairsKv, String& outErr) {
  int idx = findAppIndex(id);
  if (idx < 0) { outErr = "App not found"; return false; }
  if (!writeFileStr("/apps/" + id + ".cfg", pairsKv)) {
    outErr = "Save failed";
    return false;
  }
  if (g_apps[idx].enabled) {
    loadAppVm(idx);
    outErr = g_apps[idx].lastError;
    return !outErr.length();
  }
  return true;
}

bool setAppFlags(const String& id, bool hasEnabled, bool enabled, bool hasPin, bool pinToTap, String& outErr) {
  int idx = findAppIndex(id);
  if (idx < 0) { outErr = "App not found"; return false; }
  if (hasEnabled) g_apps[idx].enabled = enabled;
  if (hasPin) g_apps[idx].pinToTap = pinToTap;
  saveIndex();
  if (hasEnabled) {
    if (g_apps[idx].enabled) {
      if (!loadAppVm(idx)) { outErr = g_apps[idx].lastError; return false; }
    } else {
      unloadAppEnv(idx);
      g_apps[idx].statusText = "Disabled";
    }
  }
  return true;
}

bool triggerApp(const String& id, String& outErr) {
  int idx = findAppIndex(id);
  if (idx < 0) { outErr = "App not found"; return false; }
  if (!g_apps[idx].enabled) {
    g_apps[idx].enabled = true;
    saveIndex();
    if (!loadAppVm(idx)) { outErr = g_apps[idx].lastError; return false; }
  }
  if (!callAppFunc(idx, "onTrigger")) {
    outErr = g_apps[idx].lastError;
    return false;
  }
  return true;
}

bool deleteApp(const String& id, String& outErr) {
  int idx = findAppIndex(id);
  if (idx < 0) { outErr = "App not found"; return false; }
  unloadAppEnv(idx);
  LittleFS.remove("/apps/" + id + ".lua");
  LittleFS.remove("/apps/" + id + ".cfg");
  LittleFS.remove("/apps/" + id + ".kv");
  for (int i = idx; i + 1 < g_appCount; ++i) {
    g_apps[i] = g_apps[i + 1];
    g_envRefs[i] = g_envRefs[i + 1];
  }
  --g_appCount;
  g_envRefs[g_appCount] = LUA_NOREF;
  saveIndex();
  return true;
}

bool installStarter(const String& starterKey, String& outId, String& outErr) {
  for (size_t i = 0; i < STARTER_COUNT; ++i) {
    if (starterKey == STARTERS[i].id) {
      return saveAppCode(STARTERS[i].id, FPSTR(STARTERS[i].code), outId, outErr);
    }
  }
  outErr = "Starter not found";
  return false;
}

String startersJson() {
  String s = "[";
  for (size_t i = 0; i < STARTER_COUNT; ++i) {
    if (i > 0) s += ",";
    s += "{\"id\":" + escJson(STARTERS[i].id) + ",\"name\":" + escJson(STARTERS[i].name) + ",\"desc\":" + escJson(STARTERS[i].desc) + "}";
  }
  s += "]";
  return s;
}

bool sendPluginMessage(const String& id, const String& payload, String& outErr) {
  int idx = findAppIndex(id);
  if (idx < 0) { outErr = "Plugin has no Lua backend"; return false; }
  if (!g_apps[idx].enabled) {
    g_apps[idx].enabled = true;
    saveIndex();
    if (!loadAppVm(idx)) { outErr = g_apps[idx].lastError; return false; }
  }
  if (!g_L) { outErr = "Lua VM not ready"; return false; }
  lua_pushlstring(g_L, payload.c_str(), payload.length());
  if (!callAppFunc(idx, "onMessage", 1)) {
    outErr = g_apps[idx].lastError;
    return false;
  }
  return true;
}

String historyJson(const String& id, const String& series) {
  String key = sanitizeId(id) + ":" + series;
  HistorySlot* sl = findOrAllocHistory(key, false);
  String s = "{\"series\":" + escJson(series) + ",\"points\":[";
  if (sl && sl->count > 0 && sl->pts) {
    uint16_t start = (sl->count < HISTORY_CAP) ? 0 : sl->head;
    for (uint16_t i = 0; i < sl->count; ++i) {
      if (i > 0) s += ",";
      const HistoryPoint& pt = sl->pts[(start + i) % HISTORY_CAP];
      s += "[" + String(pt.ts) + "," + String(pt.val, 2) + "]";
    }
  }
  s += "]}";
  return s;
}

namespace {

String readJsonFieldStr(const String& json, const char* key, const char* defVal = "") {
  int p = findJsonChild(json.c_str(), 0, int(json.length()), String(key));
  if (p < 0) return String(defVal);
  p = skipJsonWs(json.c_str(), p, int(json.length()));
  if (p < int(json.length()) && json[p] == '"') {
    String out;
    if (readJsonStrEnd(json.c_str(), p, int(json.length()), &out) >= 0) return out;
  }
  return String(defVal);
}

} // namespace

String pluginsJson() {
  String s = "[";
  bool first = true;
  if (g_fsReady && LittleFS.exists("/plugins")) {
    File dir = LittleFS.open("/plugins");
    if (dir && dir.isDirectory()) {
      File entry = dir.openNextFile();
      while (entry) {
        if (entry.isDirectory()) {
          String rawName(entry.name());
          int sl = rawName.lastIndexOf('/');
          String pid = (sl >= 0) ? rawName.substring(sl + 1) : rawName;
          String mpath = "/plugins/" + pid + "/manifest.json";
          String manifest = readFileStr(mpath);
          String pname = readJsonFieldStr(manifest, "name", pid.c_str());
          String pdesc = readJsonFieldStr(manifest, "desc", "Packaged plugin");
          String pver = readJsonFieldStr(manifest, "version", "1.0");
          String pentry = readJsonFieldStr(manifest, "entry", "index.html");
          bool hasUi = LittleFS.exists("/plugins/" + pid + "/" + pentry);
          int appIdx = findAppIndex(pid);
          if (!first) s += ",";
          first = false;
          s += "{\"id\":" + escJson(pid);
          s += ",\"name\":" + escJson(pname);
          s += ",\"desc\":" + escJson(pdesc);
          s += ",\"version\":" + escJson(pver);
          s += ",\"entry\":" + escJson(pentry);
          s += ",\"hasUi\":" + String(hasUi ? "true" : "false");
          s += ",\"hasLua\":" + String(appIdx >= 0 ? "true" : "false");
          s += ",\"enabled\":" + String((appIdx >= 0 && g_apps[appIdx].enabled) ? "true" : "false");
          s += ",\"status\":" + escJson(appIdx >= 0 ? g_apps[appIdx].statusText : (hasUi ? "Web UI ready" : "Installed"));
          s += ",\"error\":" + escJson(appIdx >= 0 ? g_apps[appIdx].lastError : "");
          s += "}";
        }
        entry = dir.openNextFile();
      }
      dir.close();
    }
  }
  s += "]";
  return s;
}

bool fetchRemoteUrl(const String& url, String& outBody, String& outErr) {
  if (!g_wifiUp) { outErr = "Wi-Fi disconnected"; return false; }
  if (!url.startsWith("https://") && !url.startsWith("http://")) {
    outErr = "URL must start with http:// or https://";
    return false;
  }
  const size_t cap = psramFound() ? 65536 : 24576;
  int code = executeHttpRequest(url, "GET", "", "", 5000, 2500, outBody, cap);
  if (code != 200) {
    outErr = "HTTP " + String(code);
    return false;
  }
  return true;
}

bool savePluginFile(const String& id, const String& relPath, const String& content, bool finalizeLua, String& outErr) {
  if (!g_fsReady) { outErr = "LittleFS unavailable"; return false; }
  String safeId = sanitizeId(id);
  if (!safeId.length()) { outErr = "Invalid plugin ID"; return false; }
  if (!isValidRelPath(relPath)) { outErr = "Invalid file path"; return false; }
  if (!ensurePluginDir(safeId)) { outErr = "Could not create plugin folder"; return false; }
  if (relPath == "app.lua") {
    String outId;
    if (!finalizeLua) {
      LittleFS.mkdir("/apps");
      if (!writeFileStr("/apps/" + safeId + ".lua", content)) {
        outErr = "Failed to write app.lua";
        return false;
      }
      return true;
    }
    return saveAppCode(safeId, content, outId, outErr);
  }
  if (!writeFileStr("/plugins/" + safeId + "/" + relPath, content)) {
    outErr = "Write failed: " + relPath;
    return false;
  }
  if (finalizeLua && LittleFS.exists("/apps/" + safeId + ".lua")) {
    String code = readFileStr("/apps/" + safeId + ".lua");
    String outId;
    if (code.length()) return saveAppCode(safeId, code, outId, outErr);
  }
  return true;
}

bool installFromUrl(const String& kind, const String& url, String& outId, String& outErr) {
  if (kind == "lua" || url.endsWith(".lua")) {
    String code;
    if (!fetchRemoteUrl(url, code, outErr)) return false;
    return saveAppCode("", code, outId, outErr);
  }
  String manifestUrl = url;
  if (!manifestUrl.endsWith(".json")) {
    if (!manifestUrl.endsWith("/")) manifestUrl += "/";
    manifestUrl += "manifest.json";
  }
  String manifest;
  if (!fetchRemoteUrl(manifestUrl, manifest, outErr)) return false;
  int slash = manifestUrl.lastIndexOf('/');
  String baseUrl = (slash > 8) ? manifestUrl.substring(0, slash + 1) : manifestUrl;

  String pid = sanitizeId(readJsonFieldStr(manifest, "id", readJsonFieldStr(manifest, "name", "plugin").c_str()));
  if (!pid.length()) { outErr = "Manifest missing id"; return false; }
  outId = pid;

  if (!savePluginFile(pid, "manifest.json", manifest, false, outErr)) return false;

  int filesPos = findJsonChild(manifest.c_str(), 0, int(manifest.length()), "files");
  bool downloadedAny = false;
  bool hasLua = false;
  if (filesPos >= 0) {
    for (int i = 0; i < 16; ++i) {
      int itemPos = findJsonChild(manifest.c_str(), filesPos, int(manifest.length()), String(i));
      if (itemPos < 0) break;
      itemPos = skipJsonWs(manifest.c_str(), itemPos, int(manifest.length()));
      if (itemPos >= int(manifest.length()) || manifest[itemPos] != '"') continue;
      String rel;
      if (readJsonStrEnd(manifest.c_str(), itemPos, int(manifest.length()), &rel) < 0) continue;
      if (rel == "manifest.json") continue;
      String body;
      if (!fetchRemoteUrl(baseUrl + rel, body, outErr)) return false;
      if (rel == "app.lua") hasLua = true;
      if (!savePluginFile(pid, rel, body, false, outErr)) return false;
      downloadedAny = true;
    }
  }
  if (!downloadedAny) {
    String entry = readJsonFieldStr(manifest, "entry", "index.html");
    String html;
    if (fetchRemoteUrl(baseUrl + entry, html, outErr)) {
      if (!savePluginFile(pid, entry, html, false, outErr)) return false;
    }
  }
  if (hasLua) {
    String code = readFileStr("/apps/" + pid + ".lua");
    String loadedId;
    if (code.length()) return saveAppCode(pid, code, loadedId, outErr);
  }
  return true;
}

bool deletePlugin(const String& id, String& outErr) {
  if (!g_fsReady) { outErr = "LittleFS unavailable"; return false; }
  String safeId = sanitizeId(id);
  if (!safeId.length()) { outErr = "Invalid plugin ID"; return false; }
  String dirPath = "/plugins/" + safeId;
  if (LittleFS.exists(dirPath)) {
    File dir = LittleFS.open(dirPath);
    if (dir && dir.isDirectory()) {
      File f = dir.openNextFile();
      while (f) {
        String fname(f.name());
        f.close();
        if (!fname.startsWith("/")) fname = dirPath + "/" + fname;
        LittleFS.remove(fname);
        f = dir.openNextFile();
      }
      dir.close();
    }
    LittleFS.rmdir(dirPath);
  }
  if (findAppIndex(safeId) >= 0) {
    String ignored;
    deleteApp(safeId, ignored);
  }
  return true;
}

} // namespace AppEngine
