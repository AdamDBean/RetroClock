#include <Arduino.h>
#include <MD_MAX72xx.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <LittleFS.h>
#include <Update.h>
#include <time.h>
#include "PinConfig.h"
#include "ClockCore.h"
#include "TextCore.h"
#include "GatewayRegistry.h"
#include "IntegrationCore.h"
#include "BuildIdentity.h"
#include "AnimationCore.h"
#include "SeedAnimations.h"
#include "MessageSequence.h"
#include "WebUi.h"
#include "SolarCore.h"
#include "CountdownCore.h"
#include "Smoker.h"
#include "Printer.h"
#include "AppEngine.h"

// Give loopTask 16 KB so WebServer POST + Esp32Lua save/compile never hit C stack reserve limits
SET_LOOP_TASK_STACK_SIZE(16384);

struct Settings {
  String ssid, password, tz = DEFAULT_TIMEZONE;
  uint8_t brightness = 0, rotation = 0;
  int8_t offset = 1;
  bool on = true, h24 = false, zero = false, blink = true, reverse = true, mx = true, my = true;
} cfg;

Preferences prefs;
Preferences animPrefs;
static bool fsMounted = false;
WebServer server(80);
DNSServer dns;

bool otaUploadAuthorized = false;
bool storageReady = false, apActive = false, wasConnected = false, mdnsActive = false;
bool pendingWiFi = false, bootUrlShown = false;
uint32_t pendingAt = 0, disconnectAt = 0, connectedAt = 0, retryAt = 0;
String clockBootId;
String apName, csrfToken, clockHostname, clockFriendlyName = "Prototype 3";
char clockMacStr[18] = {0};

constexpr uint8_t MAX_TOUCH_PADS = 4;
struct TouchPad {
  int8_t pin = -1;
  uint8_t sensPct = 4;
  uint8_t action = 0;
  uint32_t baseline = 0, rawLast = 0, downAt = 0, lastReleaseAt = 0;
  uint8_t debounceHits = 0;
  bool active = false, longFired = false;
};
TouchPad touchPads[MAX_TOUCH_PADS];
uint32_t touchLastSample = 0;

MessageSequence::Sequencer sequencedMessage;
TextCore::Message textMessage;
String activeText, apiKey;
bool alternateMessage = false, reminderDismissed = false;
bool reminderTestActive = false;
uint16_t cycleIntervalMs = 1000;

struct Reminder {
  bool enabled = false;
  uint16_t start = 410, end = 420, interval = 1000;
  String text = "TV OFF";
  bool jump = true;
  uint8_t jumpBrightness = 15;
  uint16_t speed = 40;
} reminder;
MessageSequence::Sequencer reminderSequencer;

struct BrightnessSchedule {
  bool enabled = false;
  uint8_t mode = 1; // 0 = Fixed Time, 1 = Solar (Sunrise/Sunset)
  uint8_t dayBrightness = 15;
  uint8_t nightBrightness = 0;
  int16_t dayTime = 420;    // 07:00
  int16_t nightTime = 1200; // 20:00
  int16_t sunriseOffset = 0; // minutes
  int16_t sunsetOffset = 0;  // minutes
  float latitude = 40.7128f;
  float longitude = -74.0060f;
} brightSched;
CountdownCore::Config countdown;

static int currentHardwareIntensity = -1;
static int liveSunriseMinutes = 430;
static int liveSunsetMinutes = 1092;
static bool liveIsDay = false;
bool minuteArg(const char* name, int& result);

// Gateway & Animations
Gateway::Registry gatewayRegistry;
AnimationCore::Animation slots[16];
AnimationCore::Player animationPlayer;

// Use the same library, FC16 mapping and buffered write method as the proven baseline.
MD_MAX72XX matrix(MD_MAX72XX::FC16_HW, DISPLAY_DIN, DISPLAY_CLK, DISPLAY_CS, DISPLAY_MODULES);

void initDisplay() {
  matrix.begin();
  matrix.control(MD_MAX72XX::SHUTDOWN, cfg.on ? MD_MAX72XX::OFF : MD_MAX72XX::ON);
  matrix.control(MD_MAX72XX::INTENSITY, cfg.brightness);
}

bool reminderWindow(bool valid, const tm& local) {
  return TextCore::weekdayWindow(valid, local.tm_wday, local.tm_hour * 60 + local.tm_min, reminder.start, reminder.end, reminder.enabled);
}

void updateReminder(uint32_t tick, bool valid, const tm& local) {
  if (!reminderWindow(valid, local)) {
    reminderSequencer.stop();
    reminderDismissed = false;
    return;
  }
  if (reminderDismissed) {
    reminderSequencer.stop();
    return;
  }
  auto glyph = [](uint8_t c, uint8_t* data) -> uint8_t { return matrix.getChar(c, 8, data); };
  if (!reminderSequencer.isActive()) {
    String effText = CountdownCore::buildReminderText(reminder.text, countdown, local, valid);
    reminderSequencer.setSlots(slots, 16);
    reminderSequencer.start(effText.c_str(), true, reminder.speed, 0, reminder.interval, tick, glyph);
  } else {
    reminderSequencer.update(tick, glyph);
  }
}

static bool forceDisplayRedraw = false;
static uint32_t liveFrame[8] = {};

void renderDisplay() {
  static bool wasOff = false;
  static uint8_t previous[4][8];
  static bool drawn = false;

  if (!cfg.on) {
    memset(liveFrame, 0, sizeof(liveFrame));
    if (!wasOff) {
      matrix.clear();
      matrix.control(MD_MAX72XX::SHUTDOWN, MD_MAX72XX::ON);
      wasOff = true;
      drawn = false;
    }
    return;
  }
  const time_t now = time(nullptr);
  const bool valid = now >= 1704067200;
  struct tm local = {};
  struct tm gmt = {};
  if (valid) {
    localtime_r(&now, &local);
    gmtime_r(&now, &gmt);

    SolarCore::SolarTimes solar = SolarCore::calculate(brightSched.latitude, brightSched.longitude, local, gmt);
    if (solar.valid) {
      liveSunriseMinutes = solar.sunriseMinutes;
      liveSunsetMinutes = solar.sunsetMinutes;
    }
    int nowMinutes = local.tm_hour * 60 + local.tm_min;
    int dayStart = brightSched.dayTime;
    int nightStart = brightSched.nightTime;
    if (brightSched.mode == 1 && solar.valid) {
      dayStart = (solar.sunriseMinutes + brightSched.sunriseOffset) % 1440;
      if (dayStart < 0) dayStart += 1440;
      nightStart = (solar.sunsetMinutes + brightSched.sunsetOffset) % 1440;
      if (nightStart < 0) nightStart += 1440;
    }
    if (dayStart < nightStart) {
      liveIsDay = (nowMinutes >= dayStart && nowMinutes < nightStart);
    } else {
      liveIsDay = (nowMinutes >= dayStart || nowMinutes < nightStart);
    }
  }

  // Calculate target hardware brightness
  int targetIntensity = cfg.brightness;
  bool reminderActiveNow = (reminderTestActive || reminderSequencer.isActive() || (sequencedMessage.isActive() && alternateMessage));
  if (reminderActiveNow && reminder.jump) {
    targetIntensity = reminder.jumpBrightness;
  } else if (brightSched.enabled && valid) {
    targetIntensity = liveIsDay ? brightSched.dayBrightness : brightSched.nightBrightness;
  }

  if (wasOff) {
    matrix.control(MD_MAX72XX::SHUTDOWN, MD_MAX72XX::OFF);
    matrix.control(MD_MAX72XX::INTENSITY, targetIntensity);
    currentHardwareIntensity = targetIntensity;
    wasOff = false;
    drawn = false;
  } else if (targetIntensity != currentHardwareIntensity) {
    matrix.control(MD_MAX72XX::INTENSITY, targetIntensity);
    currentHardwareIntensity = targetIntensity;
  }

  uint32_t frame[8];
  uint8_t data[4][8];

  const uint32_t tick = millis();
  auto glyph = [](uint8_t c, uint8_t* data) -> uint8_t { return matrix.getChar(c, 8, data); };
  sequencedMessage.update(tick, glyph);
  updateReminder(tick, valid, local);

  // Hierarchy: Manual Sequenced Message > Scheduled Reminder > Standalone Animation > Clock Face
  if (sequencedMessage.isActive()) {
    if (sequencedMessage.isInClockPhase()) {
      ClockCore::face(frame, valid, local.tm_hour, local.tm_min, local.tm_sec, cfg.h24, cfg.zero, cfg.blink);
      ClockCore::shift(frame, cfg.offset);
    } else {
      sequencedMessage.render(frame, tick);
    }
  } else if (reminderSequencer.isActive()) {
    if (reminderSequencer.isInClockPhase()) {
      ClockCore::face(frame, valid, local.tm_hour, local.tm_min, local.tm_sec, cfg.h24, cfg.zero, cfg.blink);
      ClockCore::shift(frame, cfg.offset);
    } else {
      reminderSequencer.render(frame, tick);
    }
  } else if (animationPlayer.isActive()) {
    uint32_t animFrame[8];
    if (animationPlayer.getFrame(tick, animFrame)) {
      memcpy(frame, animFrame, sizeof(frame));
    } else {
      ClockCore::face(frame, valid, local.tm_hour, local.tm_min, local.tm_sec, cfg.h24, cfg.zero, cfg.blink);
      ClockCore::shift(frame, cfg.offset);
    }
  } else if (AppEngine::displayActive()) {
    AppEngine::renderDisplay(frame, tick, glyph);
  } else if (Smoker::displayActive()) {
    Smoker::renderTicker(frame, tick, cfg.h24, glyph);
  } else if (Printer::displayActive()) {
    Printer::renderDisplay(frame, tick, glyph);
  } else {
    ClockCore::face(frame, valid, local.tm_hour, local.tm_min, local.tm_sec, cfg.h24, cfg.zero, cfg.blink);
    ClockCore::shift(frame, cfg.offset);
  }

  memcpy(liveFrame, frame, sizeof(liveFrame));
  ClockCore::registers(frame, data, cfg.rotation, cfg.reverse, cfg.mx, cfg.my);
  if (!forceDisplayRedraw && drawn && memcmp(previous, data, sizeof(data)) == 0) return;
  forceDisplayRedraw = false;

  matrix.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (int y = 0; y < 8; ++y) {
    for (int x = 0; x < 32; ++x) {
      matrix.setPoint(y, 31 - x, (data[x / 8][y] & (1U << (x % 8))) != 0);
    }
  }
  matrix.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  memcpy(previous, data, sizeof(data));
  drawn = true;
}

void initAnimationSlots() {
  bool animStorage = animPrefs.begin("retro-anim", false);
  for (int i = 0; i < 16; ++i) {
    char slotKey[12];
    snprintf(slotKey, sizeof(slotKey), "slot_%02d", i + 1);
    char idStr[4];
    snprintf(idStr, sizeof(idStr), "%02d", i + 1);

    bool loaded = false;
    char fsPath[24];
    snprintf(fsPath, sizeof(fsPath), "/anim_%02d.bin", i + 1);
    uint8_t buf[2200];
    if (fsMounted && LittleFS.exists(fsPath)) {
      File f = LittleFS.open(fsPath, "r");
      if (f) {
        size_t len = f.read(buf, sizeof(buf));
        f.close();
        if (len > 30) {
          loaded = AnimationCore::deserializeBinary(buf, len, slots[i]);
        }
      }
    }
    if (!loaded && animStorage && animPrefs.isKey(slotKey)) {
      size_t len = animPrefs.getBytes(slotKey, buf, sizeof(buf));
      if (len > 30) {
        loaded = AnimationCore::deserializeBinary(buf, len, slots[i]);
      }
    }
    if (loaded) {
      strncpy(slots[i].id, idStr, sizeof(slots[i].id) - 1);
      slots[i].id[sizeof(slots[i].id) - 1] = '\0';
    }

    if (!loaded || slots[i].frameCount == 0) {
      slots[i].clear();
      strncpy(slots[i].id, idStr, sizeof(slots[i].id) - 1);
      AnimationCore::ParseError err;
      if (i == 0) AnimationCore::parse(SEED_HEART, strlen(SEED_HEART), slots[i], err);
      else if (i == 1) AnimationCore::parse(SEED_WAVE, strlen(SEED_WAVE), slots[i], err);
      else if (i == 2) AnimationCore::parse(SEED_COUNTDOWN, strlen(SEED_COUNTDOWN), slots[i], err);
      else if (i == 3) AnimationCore::parse(SEED_EYES, strlen(SEED_EYES), slots[i], err);
      else if (i == 4) AnimationCore::parse(SEED_WAVE_HAND, strlen(SEED_WAVE_HAND), slots[i], err);
      else if (i == 5) AnimationCore::parse(SEED_PACMAN, strlen(SEED_PACMAN), slots[i], err);
      else if (i == 6) AnimationCore::parse(SEED_CAT, strlen(SEED_CAT), slots[i], err);
      else if (i == 7) AnimationCore::parse(SEED_FIREWORKS, strlen(SEED_FIREWORKS), slots[i], err);
      else if (i == 8) AnimationCore::parse(SEED_COFFEE, strlen(SEED_COFFEE), slots[i], err);
      else {
        snprintf(slots[i].name, sizeof(slots[i].name), "SLOT %02d", i + 1);
      }
    }
  }
  sequencedMessage.setSlots(slots, 16);
}

void loadSettings() {
  storageReady = prefs.begin("retro-clock", false);
  if (!storageReady) return;

  cfg.ssid = prefs.getString("ssid", "");
  cfg.password = prefs.getString("pass", "");
  cfg.tz = prefs.getString("tz", DEFAULT_TIMEZONE);
  cfg.brightness = prefs.getUChar("bright", 0);
  if (cfg.brightness > 15) cfg.brightness = 0;
  cfg.rotation = prefs.getUChar("rot", 0);
  if (cfg.rotation > 3) cfg.rotation = 0;
  cfg.offset = prefs.getChar("offset", 1);
  if (cfg.offset < -2 || cfg.offset > 2) cfg.offset = 1;

  cfg.on = prefs.getBool("on", true);
  cfg.h24 = prefs.getBool("h24", false);
  cfg.zero = prefs.getBool("zero", false);
  cfg.blink = prefs.getBool("blink", true);
  cfg.reverse = prefs.getBool("reverse", true);
  cfg.mx = prefs.getBool("mx", true);
  cfg.my = prefs.getBool("my", true);

  String defaultName = "Prototype Clock";
  if (strcmp(clockMacStr, "c0:4e:30:2f:83:14") == 0) {
    defaultName = "Prototype 2";
  } else if (strcmp(clockMacStr, "dc:da:0c:77:6b:28") == 0) {
    defaultName = "Prototype 3";
  }
  clockFriendlyName = prefs.getString("name", defaultName);

  const String savedReminder = prefs.getString("reminder", "");
  int a = savedReminder.indexOf('|'), b = savedReminder.indexOf('|', a + 1), c = savedReminder.indexOf('|', b + 1), d = savedReminder.indexOf('|', c + 1);
  if (a == 1 && b > a && c > b && d > c) {
    int start = savedReminder.substring(a + 1, b).toInt(), end = savedReminder.substring(b + 1, c).toInt(), interval = savedReminder.substring(c + 1, d).toInt();
    String text = savedReminder.substring(d + 1);
    if (start >= 0 && start < end && end <= 1439 && interval >= 500 && interval <= 10000 && TextCore::validText(text.c_str(), text.length())) {
      reminder.enabled = savedReminder[0] == '1';
      reminder.start = start;
      reminder.end = end;
      reminder.interval = interval;
      reminder.text = text;
    }
  }

  brightSched.enabled = prefs.getBool("bs_on", false);
  brightSched.mode = prefs.getUChar("bs_mode", 1);
  brightSched.dayBrightness = prefs.getUChar("bs_day_bri", 15);
  if (brightSched.dayBrightness > 15) brightSched.dayBrightness = 15;
  brightSched.nightBrightness = prefs.getUChar("bs_night_bri", 0);
  if (brightSched.nightBrightness > 15) brightSched.nightBrightness = 0;
  brightSched.dayTime = prefs.getShort("bs_day_time", 420);
  brightSched.nightTime = prefs.getShort("bs_night_time", 1200);
  brightSched.sunriseOffset = prefs.getShort("bs_rise_off", 0);
  brightSched.sunsetOffset = prefs.getShort("bs_set_off", 0);
  brightSched.latitude = prefs.getFloat("bs_lat", 40.7128f);
  brightSched.longitude = prefs.getFloat("bs_lon", -74.0060f);

  reminder.jump = prefs.getBool("rem_jump", true);
  reminder.jumpBrightness = prefs.getUChar("rem_bri", 15);
  if (reminder.jumpBrightness > 15) reminder.jumpBrightness = 15;
  reminder.speed = prefs.getUShort("rem_spd", 40);
  if (reminder.speed < 20 || reminder.speed > 200) reminder.speed = 40;

  countdown.enabled = prefs.getBool("cd_on", true);
  countdown.name = prefs.getString("cd_name", "HALLOWEEN");
  countdown.month = prefs.getUChar("cd_mon", 10);
  countdown.day = prefs.getUChar("cd_day", 31);
  countdown.year = prefs.getUShort("cd_year", 0);
  countdown.excitedMessage = prefs.getString("cd_msg", "HAPPY HALLOWEEN!!");
  countdown.includeInReminder = prefs.getBool("cd_rem", true);
  countdown.reminderMode = prefs.getUChar("cd_mode", 0);

  apiKey = prefs.getString("apiKey", "");
  for (uint8_t i = 0; i < MAX_TOUCH_PADS; ++i) {
    String pKey = "tp" + String(i) + "p";
    String sKey = "tp" + String(i) + "s";
    String aKey = "tp" + String(i) + "a";
    int8_t defPin = (i == 0 && TOUCH_PIN != 255) ? int8_t(TOUCH_PIN) : -1;
    touchPads[i].pin = int8_t(prefs.getChar(pKey.c_str(), defPin));
    touchPads[i].sensPct = constrain(prefs.getUChar(sKey.c_str(), 4), 1, 25);
    touchPads[i].action = constrain(prefs.getUChar(aKey.c_str(), 0), 0, 5);
  }
  bool keyOK = apiKey.length() == 32;
  for (size_t i = 0; i < apiKey.length(); ++i) {
    if (!strchr("0123456789abcdef", apiKey[i])) keyOK = false;
  }
  if (!keyOK) {
    char key[33];
    snprintf(key, sizeof(key), "%08lx%08lx%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random(), (unsigned long)esp_random(), (unsigned long)esp_random());
    apiKey = key;
    if (prefs.putString("apiKey", apiKey) != 32 || prefs.getString("apiKey", "") != apiKey) apiKey = "";
  }

  // Load gateway peers from persistent NVS
  String savedPeers = prefs.getString("peers", "");
  gatewayRegistry.deserializeNvs(savedPeers.c_str());

  // Auto-label existing peers if they have old location names
  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    Gateway::ClockDevice* dev = gatewayRegistry.getMutable(i);
    if (!dev) continue;
    if (strcasecmp(dev->mac, "c0:4e:30:2f:83:14") == 0 && (strcmp(dev->name, "Basement Gaming Room") == 0 || strcmp(dev->name, "Basement clock") == 0 || strcmp(dev->name, "Basement") == 0)) {
      strncpy(dev->name, "Prototype 2", sizeof(dev->name) - 1);
    } else if (strcasecmp(dev->mac, "dc:da:0c:77:6b:28") == 0 && (strcmp(dev->name, "Living Room") == 0 || strcmp(dev->name, "Living room") == 0 || strcmp(dev->name, "Prototype 1") == 0)) {
      strncpy(dev->name, "Prototype 3", sizeof(dev->name) - 1);
    }
  }

  if (prefs.getUChar("driver", 0) != 1) {
    cfg.rotation = 0;
    cfg.reverse = true;
    cfg.mx = true;
    cfg.my = true;
    cfg.brightness = 2;
  }
}

bool saveDisplaySettings() {
  if (!storageReady) return false;
  bool ok = prefs.putString("tz", cfg.tz) > 0;
  ok = (prefs.putUChar("bright", cfg.brightness) == 1) && ok;
  ok = (prefs.putUChar("rot", cfg.rotation) == 1) && ok;
  ok = (prefs.putChar("offset", cfg.offset) == 1) && ok;
  const char* keys[] = {"on", "h24", "zero", "blink", "reverse", "mx", "my"};
  const bool values[] = {cfg.on, cfg.h24, cfg.zero, cfg.blink, cfg.reverse, cfg.mx, cfg.my};
  for (int i = 0; i < 7; ++i) ok = (prefs.putBool(keys[i], values[i]) == 1) && ok;
  return ok;
}

bool saveBrightnessSchedule() {
  if (!storageReady) return false;
  prefs.putBool("bs_on", brightSched.enabled);
  prefs.putUChar("bs_mode", brightSched.mode);
  prefs.putUChar("bs_day_bri", brightSched.dayBrightness);
  prefs.putUChar("bs_night_bri", brightSched.nightBrightness);
  prefs.putShort("bs_day_time", brightSched.dayTime);
  prefs.putShort("bs_night_time", brightSched.nightTime);
  prefs.putShort("bs_rise_off", brightSched.sunriseOffset);
  prefs.putShort("bs_set_off", brightSched.sunsetOffset);
  prefs.putFloat("bs_lat", brightSched.latitude);
  prefs.putFloat("bs_lon", brightSched.longitude);
  prefs.putBool("rem_jump", reminder.jump);
  prefs.putUChar("rem_bri", reminder.jumpBrightness);
  return true;
}

bool saveCountdownSettings() {
  if (!storageReady) return false;
  prefs.putBool("cd_on", countdown.enabled);
  prefs.putString("cd_name", countdown.name);
  prefs.putUChar("cd_mon", countdown.month);
  prefs.putUChar("cd_day", countdown.day);
  prefs.putUShort("cd_year", countdown.year);
  prefs.putString("cd_msg", countdown.excitedMessage);
  prefs.putBool("cd_rem", countdown.includeInReminder);
  prefs.putUChar("cd_mode", countdown.reminderMode);
  return true;
}

String quoteJson(const String& s) {
  String out = "\"";
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); ++i) {
    const uint8_t c = s[i];
    if (c == '"' || c == '\\') {
      out += '\\';
      out += char(c);
    } else if (c < 32) {
      char escaped[7];
      snprintf(escaped, sizeof(escaped), "\\u%04x", c);
      out += escaped;
    } else out += char(c);
  }
  return out + '"';
}

void reply(int code, const String& message) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", "{\"message\":" + quoteJson(message) + "}");
}

bool authorized() {
  if (!server.hasArg("_token") || server.arg("_token") != csrfToken) {
    reply(403, "Reload the page and retry.");
    return false;
  }
  return true;
}

bool integrationAuthorized() {
  if (!apiKey.length()) {
    reply(503, "Integration key unavailable. Persistent storage must work first.");
    return false;
  }
  if (server.header("X-Clock-Key") != apiKey) {
    reply(403, "Invalid or missing X-Clock-Key header.");
    return false;
  }
  return true;
}

bool integerArg(const char* name, int maximum, int& value) {
  if (!server.hasArg(name)) return false;
  String s = server.arg(name);
  if (!s.length() || s.length() > 5) return false;
  for (size_t i = 0; i < s.length(); ++i) if (s[i] < '0' || s[i] > '9') return false;
  value = s.toInt();
  return value <= maximum;
}

void startAP() {
  if (apActive) {
    connectedAt = millis();
    return;
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  apActive = WiFi.softAP(apName.c_str(), SETUP_PASSWORD);
  if (apActive) {
    dns.start(53, "*", WiFi.softAPIP());
    connectedAt = millis();
    Serial.printf("Setup Wi-Fi: %s / http://192.168.4.1\n", apName.c_str());
  }
}

String sanitizeHostname(const String& friendly) {
  String out;
  bool lastDash = false;
  for (size_t i = 0; i < friendly.length() && out.length() < 24; ++i) {
    char c = friendly[i];
    if (c >= 'A' && c <= 'Z') c = char(c + ('a' - 'A'));
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      out += c;
      lastDash = false;
    } else if (!lastDash && out.length() > 0) {
      out += '-';
      lastDash = true;
    }
  }
  while (out.endsWith("-")) out.remove(out.length() - 1);
  return out.length() ? out : String("retroclock");
}

void refreshMdnsHostname() {
  String nextHost = sanitizeHostname(clockFriendlyName);
  if (nextHost == clockHostname) {
    if (mdnsActive) MDNS.addServiceTxt(String("retroclock"), String("tcp"), String("name"), clockFriendlyName);
    return;
  }
  clockHostname = nextHost;
  WiFi.setHostname(clockHostname.c_str());
  if (mdnsActive) {
    MDNS.end();
    mdnsActive = false;
  }
  if (WiFi.status() == WL_CONNECTED) {
    mdnsActive = MDNS.begin(clockHostname.c_str());
    if (mdnsActive) {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService("retroclock", "tcp", 80);
      MDNS.addServiceTxt(String("retroclock"), String("tcp"), String("mac"), String(clockMacStr));
      MDNS.addServiceTxt(String("retroclock"), String("tcp"), String("name"), clockFriendlyName);
    }
  }
  gatewayRegistry.setLocalClock(clockMacStr, clockFriendlyName.c_str(), clockHostname.c_str(),
                                WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "", apiKey.c_str());
}

void showClockUrlBanner();

void startStation() {
  if (!cfg.ssid.length()) {
    startAP();
    return;
  }
  if (mdnsActive) {
    MDNS.end();
    mdnsActive = false;
  }
  WiFi.disconnect(false, false);
  wasConnected = false;
  disconnectAt = millis();
  retryAt = millis();
  WiFi.begin(cfg.ssid.c_str(), cfg.password.c_str());
}

void serviceWiFi() {
  const uint32_t now = millis();
  if (pendingWiFi && int32_t(now - pendingAt) >= 0) {
    pendingWiFi = false;
    startStation();
  }
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    connectedAt = now;
    configTzTime(cfg.tz.c_str(), NTP_SERVER_1, NTP_SERVER_2);
    mdnsActive = MDNS.begin(clockHostname.c_str());
    if (mdnsActive) {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService("retroclock", "tcp", 80);
      MDNS.addServiceTxt(String("retroclock"), String("tcp"), String("mac"), String(clockMacStr));
      MDNS.addServiceTxt(String("retroclock"), String("tcp"), String("name"), clockFriendlyName);
    }
    gatewayRegistry.updateStatus(clockMacStr, true, WiFi.localIP().toString().c_str());
    Serial.printf("Clock: http://%s / http://%s.local\n", WiFi.localIP().toString().c_str(), clockHostname.c_str());
    if (!bootUrlShown) {
      bootUrlShown = true;
      if (!sequencedMessage.isActive() && !reminderSequencer.isActive() && !animationPlayer.isActive()) {
        showClockUrlBanner();
      }
    }
  }
  if (!connected && wasConnected) {
    disconnectAt = now;
    if (mdnsActive) {
      MDNS.end();
      mdnsActive = false;
    }
  }
  if (!connected) {
    if (!cfg.ssid.length() || uint32_t(now - disconnectAt) >= 30000) startAP();
    if (cfg.ssid.length() && uint32_t(now - retryAt) >= 30000) {
      retryAt = now;
      WiFi.reconnect();
    }
  } else if (apActive && uint32_t(now - connectedAt) >= 60000) {
    dns.stop();
    WiFi.softAPdisconnect(true);
    apActive = false;
    WiFi.mode(WIFI_STA);
  }
  wasConnected = connected;
}

void statusRoute() {
  renderDisplay();
  const bool connected = WiFi.status() == WL_CONNECTED;
  const time_t now = time(nullptr);
  const bool valid = now >= 1704067200;
  char clockText[24] = "--:--";
  struct tm local = {};
  if (valid) {
    localtime_r(&now, &local);
    if (cfg.h24) snprintf(clockText, sizeof(clockText), cfg.zero ? "%02d:%02d:%02d" : "%d:%02d:%02d", local.tm_hour, local.tm_min, local.tm_sec);
    else snprintf(clockText, sizeof(clockText), "%d:%02d:%02d %s", ClockCore::displayHour(local.tm_hour, false), local.tm_min, local.tm_sec, local.tm_hour < 12 ? "AM" : "PM");
  }

  String s = "{\"time\":" + quoteJson(clockText) + ",\"timeValid\":" + (valid ? "true" : "false");
  s += ",\"connected\":" + String(connected ? "true" : "false") + ",\"ssid\":" + quoteJson(connected ? WiFi.SSID() : String(""));
  s += ",\"savedSsid\":" + quoteJson(cfg.ssid) + ",\"ip\":" + quoteJson(connected ? WiFi.localIP().toString() : String(""));
  s += ",\"hostname\":" + quoteJson(clockHostname) + ",\"mac\":" + quoteJson(clockMacStr) + ",\"name\":" + quoteJson(clockFriendlyName);
  s += ",\"ap\":";
  s += (apActive ? "true" : "false");
  s += ",\"apName\":" + quoteJson(apName);
  s += ",\"token\":" + quoteJson(csrfToken) + ",\"tz\":" + quoteJson(cfg.tz);
  s += ",\"brightness\":" + String(currentHardwareIntensity >= 0 ? currentHardwareIntensity : cfg.brightness) + ",\"rotation\":" + String(cfg.rotation) + ",\"offset\":" + String(int(cfg.offset));
  const char* keys[] = {"on", "h24", "zero", "blink", "reverse", "mx", "my"};
  const bool values[] = {cfg.on, cfg.h24, cfg.zero, cfg.blink, cfg.reverse, cfg.mx, cfg.my};
  for (int i = 0; i < 7; ++i) s += ",\"" + String(keys[i]) + "\":" + (values[i] ? "true" : "false");

  const bool manual = sequencedMessage.isActive(), scheduled = !manual && reminderSequencer.isActive(), hasText = manual || scheduled;
  const bool cycling = manual ? alternateMessage : scheduled;
  s += ",\"mode\":" + quoteJson(hasText ? (cycling ? "cycle" : "text") : (animationPlayer.isActive() ? "animation" : "clock"));
  s += ",\"text\":" + quoteJson(manual ? activeText : (scheduled ? reminder.text : String("")));
  s += ",\"messageSource\":" + quoteJson(manual ? (reminderTestActive ? "reminder-test" : "manual") : (scheduled ? "schedule" : "none"));
  s += ",\"reminderTestActive\":" + String(reminderTestActive ? "true" : "false");
  s += ",\"textSpeed\":" + String(manual ? sequencedMessage.speed : reminder.speed) + ",\"textDuration\":" + String(manual ? (sequencedMessage.durationMs / 1000) : 0) + ",\"textInterval\":" + String(manual ? cycleIntervalMs : reminder.interval);
  s += ",\"reminderEnabled\":" + String(reminder.enabled ? "true" : "false") + ",\"reminderText\":" + quoteJson(reminder.text);
  s += ",\"reminderStart\":" + String(reminder.start) + ",\"reminderEnd\":" + String(reminder.end) + ",\"reminderInterval\":" + String(reminder.interval) + ",\"reminderSpeed\":" + String(reminder.speed);
  s += ",\"animActive\":" + String(animationPlayer.isActive() ? "true" : "false");
  s += ",\"animId\":" + quoteJson(animationPlayer.isActive() && animationPlayer.getAnimation() ? animationPlayer.getAnimation()->id : "");
  s += ",\"animName\":" + quoteJson(animationPlayer.isActive() && animationPlayer.getAnimation() ? animationPlayer.getAnimation()->name : "");
  s += ",\"enrolledCount\":" + String(gatewayRegistry.size());
  s += ",\"schedEnabled\":" + String(brightSched.enabled ? "true" : "false");
  s += ",\"schedMode\":" + String(brightSched.mode);
  s += ",\"dayBri\":" + String(brightSched.dayBrightness);
  s += ",\"nightBri\":" + String(brightSched.nightBrightness);
  s += ",\"dayTime\":" + String(brightSched.dayTime);
  s += ",\"nightTime\":" + String(brightSched.nightTime);
  s += ",\"sunriseOffset\":" + String(brightSched.sunriseOffset);
  s += ",\"sunsetOffset\":" + String(brightSched.sunsetOffset);
  s += ",\"lat\":" + String(brightSched.latitude, 4);
  s += ",\"lon\":" + String(brightSched.longitude, 4);
  s += ",\"sunrise\":" + String(liveSunriseMinutes);
  s += ",\"sunset\":" + String(liveSunsetMinutes);
  s += ",\"isDay\":" + String(liveIsDay ? "true" : "false");
  s += ",\"reminderJump\":" + String(reminder.jump ? "true" : "false");
  s += ",\"reminderJumpBri\":" + String(reminder.jumpBrightness);
  int cdDays = CountdownCore::getDaysRemaining(countdown, local);
  String cdText = CountdownCore::formatCountdownMessage(countdown, cdDays);
  String cdRemPreview = CountdownCore::buildReminderText(reminder.text, countdown, local, valid);
  s += ",\"cdEnabled\":" + String(countdown.enabled ? "true" : "false");
  s += ",\"cdName\":" + quoteJson(countdown.name);
  s += ",\"cdMonth\":" + String(countdown.month);
  s += ",\"cdDay\":" + String(countdown.day);
  s += ",\"cdYear\":" + String(countdown.year);
  s += ",\"cdExcited\":" + quoteJson(countdown.excitedMessage);
  s += ",\"cdReminder\":" + String(countdown.includeInReminder ? "true" : "false");
  s += ",\"cdMode\":" + String(countdown.reminderMode);
  s += ",\"cdDays\":" + String(cdDays);
  s += ",\"cdText\":" + quoteJson(cdText);
  s += ",\"cdRemPreview\":" + quoteJson(cdRemPreview);
  int32_t tPct = 0;
  if (touchPads[0].pin >= 0 && touchPads[0].baseline > 0) {
    tPct = int32_t(touchPads[0].rawLast) - int32_t(touchPads[0].baseline);
    tPct = (tPct * 100) / int32_t(touchPads[0].baseline);
  }
  s += ",\"touchPin\":" + String(int(touchPads[0].pin));
  s += ",\"touchRaw\":" + String(touchPads[0].rawLast);
  s += ",\"touchBase\":" + String(touchPads[0].baseline);
  s += ",\"touchPct\":" + String(tPct);
  s += ",\"touchActive\":" + String(touchPads[0].active ? "true" : "false");
  s += ",\"touchPads\":[";
  for (uint8_t i = 0; i < MAX_TOUCH_PADS; ++i) {
    if (i > 0) s += ",";
    const TouchPad& p = touchPads[i];
    int32_t pct = (p.pin >= 0 && p.baseline > 0) ? ((int32_t(p.rawLast) - int32_t(p.baseline)) * 100) / int32_t(p.baseline) : 0;
    s += "{\"slot\":" + String(i) + ",\"pin\":" + String(int(p.pin)) + ",\"sens\":" + String(p.sensPct) +
         ",\"act\":" + String(p.action) + ",\"raw\":" + String(p.rawLast) + ",\"base\":" + String(p.baseline) +
         ",\"pct\":" + String(pct) + ",\"active\":" + String(p.active ? "true" : "false") + "}";
  }
  s += "]";
  s += ",\"printer\":" + Printer::statusJson();
  s += ",\"apps\":" + AppEngine::listJson();
  s += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

void executeLocalMessage(const String& mode, const String& text, int speed, int duration, int interval) {
  if (mode == "clock") {
    sequencedMessage.stop();
    textMessage.stop();
    activeText = "";
    reminderTestActive = false;
    reminderDismissed = true;
    reminderSequencer.stop();
    animationPlayer.stop();
    renderDisplay();
    return;
  }
  activeText = text;
  alternateMessage = (mode == "cycle");
  bool singlePass = (mode == "once");
  cycleIntervalMs = interval ? interval : 1000;
  reminderTestActive = false;
  animationPlayer.stop();
  auto glyph = [](uint8_t c, uint8_t* data) -> uint8_t { return matrix.getChar(c, 8, data); };
  sequencedMessage.start(text.c_str(), alternateMessage, speed, uint32_t(duration) * 1000, cycleIntervalMs, millis(), glyph, singlePass);
  renderDisplay();
}

void showClockUrlBanner() {
  String msg = "http://" + clockHostname + ".local";
  if (WiFi.status() == WL_CONNECTED) {
    msg += "  " + WiFi.localIP().toString();
  } else if (apActive) {
    msg = apName + " 192.168.4.1";
  }
  executeLocalMessage("once", msg, 40, 0, 1000);
}

bool isValidTouchPin(int pin) {
  if (pin == DISPLAY_DIN || pin == DISPLAY_CS || pin == DISPLAY_CLK) return false;
#if CONFIG_IDF_TARGET_ESP32S3
  return (pin >= 1 && pin <= 14);
#else
  return (pin == 0 || pin == 2 || pin == 4 || (pin >= 12 && pin <= 15) || pin == 27 || pin == 32 || pin == 33);
#endif
}

void calibrateTouchPad(uint8_t idx) {
  if (idx >= MAX_TOUCH_PADS) return;
  TouchPad& pad = touchPads[idx];
  if (pad.pin < 0 || !isValidTouchPin(pad.pin)) {
    pad.baseline = 0;
    pad.rawLast = 0;
    pad.active = false;
    pad.debounceHits = 0;
    return;
  }
  uint64_t sum = 0;
  for (int i = 0; i < 8; ++i) {
    sum += touchRead(pad.pin);
    delay(5);
  }
  pad.baseline = uint32_t(sum / 8);
  pad.rawLast = pad.baseline;
  pad.active = false;
  pad.debounceHits = 0;
}

void initTouch() {
  for (uint8_t i = 0; i < MAX_TOUCH_PADS; ++i) {
    if (!isValidTouchPin(touchPads[i].pin)) touchPads[i].pin = -1;
    calibrateTouchPad(i);
  }
}

void runTouchAction(const TouchPad& pad) {
  if (sequencedMessage.isActive() || reminderTestActive || reminderSequencer.isActive()) {
    executeLocalMessage("clock", "", 40, 0, 1000);
    return;
  }
  switch (pad.action) {
    case 1:
      if (Printer::isEnabled()) { Printer::toggleView(); renderDisplay(); }
      break;
    case 2: {
      brightSched.enabled = false;
      cfg.brightness = (cfg.brightness < 5) ? 5 : ((cfg.brightness < 15) ? 15 : 0);
      if (storageReady) {
        prefs.putBool("bs_on", false);
        prefs.putUChar("bright", cfg.brightness);
      }
      renderDisplay();
      break;
    }
    case 3:
      AppEngine::handleTouchTap(pad.pin);
      renderDisplay();
      break;
    case 4:
      showClockUrlBanner();
      break;
    case 5:
      cfg.on = !cfg.on;
      if (storageReady) prefs.putBool("on", cfg.on);
      forceDisplayRedraw = true;
      renderDisplay();
      break;
    default:
      if (AppEngine::handleTouchTap(pad.pin)) {
        renderDisplay();
      } else if (Printer::isEnabled() && Printer::getGlobalConfig().touchFlip) {
        Printer::toggleView();
        renderDisplay();
      } else {
        showClockUrlBanner();
      }
      break;
  }
}

void updateTouch() {
  const uint32_t now = millis();
  if (uint32_t(now - touchLastSample) < 30U) return;
  touchLastSample = now;

  for (uint8_t i = 0; i < MAX_TOUCH_PADS; ++i) {
    TouchPad& pad = touchPads[i];
    if (pad.pin < 0) continue;
    uint32_t raw = touchRead(pad.pin);
    pad.rawLast = raw;
    if (pad.baseline == 0) {
      pad.baseline = raw;
      continue;
    }

#if CONFIG_IDF_TARGET_ESP32S3
    const uint32_t delta = max<uint32_t>(100U, (pad.baseline * uint32_t(pad.sensPct)) / 100U);
    const bool pressedNow = (raw > pad.baseline + delta);
#else
    const uint32_t delta = max<uint32_t>(2U, (pad.baseline * uint32_t(pad.sensPct)) / 100U);
    const bool pressedNow = (raw + delta < pad.baseline);
#endif

    if (pressedNow) {
      if (!pad.active) {
        if (++pad.debounceHits >= 2) {
          pad.active = true;
          pad.downAt = now;
          pad.longFired = false;
        }
      } else if (!pad.longFired && uint32_t(now - pad.downAt) >= 1200U) {
        pad.longFired = true;
        showClockUrlBanner();
      }
    } else {
      pad.debounceHits = 0;
      if (pad.active) {
        pad.active = false;
        pad.lastReleaseAt = now;
        if (!pad.longFired && uint32_t(now - pad.downAt) >= 40U) {
          runTouchAction(pad);
        }
      } else if (uint32_t(now - pad.lastReleaseAt) > 600U) {
        pad.baseline = (pad.baseline * 31U + raw) / 32U;
      }
    }
  }
}

bool sendToPeer(const Gateway::ClockDevice& peer, const String& path, const String& payload, Gateway::DispatchResult& result) {
  strncpy(result.mac, peer.mac, sizeof(result.mac) - 1);
  strncpy(result.name, peer.name, sizeof(result.name) - 1);

  if (peer.isLocal) {
    result.success = true;
    result.httpCode = 200;
    strncpy(result.message, "Processed locally", sizeof(result.message) - 1);
    return true;
  }

  if (WiFi.status() != WL_CONNECTED) {
    result.success = false;
    result.httpCode = 503;
    strncpy(result.message, "Gateway Wi-Fi not connected", sizeof(result.message) - 1);
    return false;
  }

  WiFiClient client;
  HTTPClient http;
  String url = "http://";
  url += (peer.lastIp[0] ? peer.lastIp : peer.hostname);
  url += path;

  http.begin(client, url);
  http.setConnectTimeout(1200);
  http.setTimeout(1200);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  if (peer.apiKey[0]) {
    http.addHeader("X-Clock-Key", peer.apiKey);
  }
  int code = http.POST(payload);
  result.httpCode = code;
  if (code == 200) {
    result.success = true;
    strncpy(result.message, "Delivered", sizeof(result.message) - 1);
  } else {
    result.success = false;
    char errMsg[48];
    snprintf(errMsg, sizeof(errMsg), "HTTP %d", code);
    strncpy(result.message, errMsg, sizeof(result.message) - 1);
  }
  http.end();
  return result.success;
}

void corsHeaders(const char* methods = "POST, OPTIONS, GET") {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Headers", "X-Clock-Key, Content-Type");
  server.sendHeader("Access-Control-Allow-Methods", methods);
  server.sendHeader("Access-Control-Max-Age", "600");
}

// One authenticated operational path for Home Assistant and existing message UI.
// Peer forwarding explicitly selects local so symmetric registries cannot recurse.
void controlDispatch(const String& action, const char* defaultTarget) {
  const String mode = server.hasArg("mode") ? server.arg("mode") : "text";
  const String text = server.arg("text");
  int speed = 80, duration = 60, interval = 1000, slot = 0, brightness = 0;
  bool stop = false, on = true;
  if (action == "message") {
    if (mode != "clock" && mode != "text" && mode != "cycle") {reply(400, "Choose text, cycle or clock mode."); return;}
    if (mode != "clock") {
      if (!TextCore::validText(text.c_str(), text.length())) {reply(400, "Enter 1-160 printable ASCII characters, including a non-space character."); return;}
      if (server.hasArg("speed") && (!integerArg("speed", 200, speed) || speed < 30)) {reply(400, "Speed must be 30-200 ms per pixel."); return;}
      if (server.hasArg("duration") && !integerArg("duration", 3600, duration)) {reply(400, "Duration must be 0-3600 seconds."); return;}
      if (server.hasArg("interval") && (!integerArg("interval", 10000, interval) || interval < 500)) {reply(400, "Interval must be 500-10000 ms."); return;}
    }
  } else if (action == "animation") {
    if (server.hasArg("stop") && !Integration::boolean(server.arg("stop").c_str(), stop)) {reply(400, "stop must be true or false."); return;}
    stop = stop || server.arg("id") == "00" || server.arg("mode") == "clock";
    if (!stop && (!Integration::unsignedInt(server.arg("id").c_str(), 16, slot) || slot < 1)) {reply(400, "Animation ID must be 01-16."); return;}
  } else if (action == "brightness") {
    if (!integerArg("brightness", 15, brightness)) {reply(400, "Brightness must be 0-15."); return;}
  } else if (action == "power") {
    if (!server.hasArg("on") || !Integration::boolean(server.arg("on").c_str(), on)) {reply(400, "on must be true or false."); return;}
  } else if (action != "clock" && action != "sync") {reply(400, "Unknown clock command."); return;}

  if (server.hasArg("target") && server.hasArg("targets") && server.arg("target") != server.arg("targets")) {reply(400, "Conflicting target and targets fields."); return;}
  const String target = server.hasArg("target") ? server.arg("target") : (server.hasArg("targets") ? server.arg("targets") : String(defaultTarget));
  bool selected[Gateway::MAX_CLOCKS]; String error;
  if (!Integration::select(gatewayRegistry, target.c_str(), selected, error)) {reply(400, error); return;}

  String payload = "target=local&command=" + action;
  if (action == "message") payload += "&mode=" + mode + "&text=" + Integration::formEncode(text.c_str()) + "&speed=" + String(speed) + "&duration=" + String(duration) + "&interval=" + String(interval);
  else if (action == "animation") payload += stop ? "&stop=1" : "&id=" + String(slot);
  else if (action == "brightness") payload += "&brightness=" + String(brightness);
  else if (action == "power") payload += on ? "&on=1" : "&on=0";

  Gateway::DispatchResult results[Gateway::MAX_CLOCKS]; size_t count = 0;
  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    if (!selected[i]) continue;
    const auto* dev = gatewayRegistry.get(i);
    auto& result = results[count++];
    if (!dev->isLocal) {sendToPeer(*dev, "/api/control", payload, result); continue;}
    strncpy(result.mac, dev->mac, sizeof(result.mac)-1);
    strncpy(result.name, dev->name, sizeof(result.name)-1);
    result.success = true; result.httpCode = 200;
    strncpy(result.message, "Applied locally", sizeof(result.message)-1);
    if (action == "clock" || (action == "message" && mode == "clock") || (action == "animation" && stop)) {
      executeLocalMessage("clock", "", 80, 0, 1000);
    } else if (action == "message") {
      executeLocalMessage(mode, text, speed, duration, interval);
    } else if (action == "animation") {
      if (!slots[slot-1].frameCount) {
        result.success = false; result.httpCode = 404;
        strncpy(result.message, "Animation slot is empty", sizeof(result.message)-1);
      } else {
        sequencedMessage.stop(); textMessage.stop(); reminderSequencer.stop();
        reminderTestActive = false;
        animationPlayer.start(&slots[slot-1], millis()); renderDisplay();
      }
    } else if (action == "brightness") {
      if (!storageReady) {result.success = false; result.httpCode = 503; strncpy(result.message, "Storage unavailable", sizeof(result.message)-1); continue;}
      cfg.brightness = brightness;
      if (brightSched.enabled) {
        if (liveIsDay) {brightSched.dayBrightness = brightness; prefs.putUChar("bs_day_bri", brightness);}
        else {brightSched.nightBrightness = brightness; prefs.putUChar("bs_night_bri", brightness);}
      }
      matrix.control(MD_MAX72XX::INTENSITY, cfg.brightness);
      currentHardwareIntensity = cfg.brightness;
      prefs.putUChar("bright", cfg.brightness); renderDisplay();
    } else if (action == "power") {
      cfg.on = on;
      matrix.control(MD_MAX72XX::SHUTDOWN, cfg.on ? MD_MAX72XX::OFF : MD_MAX72XX::ON);
      forceDisplayRedraw = true; renderDisplay();
      if (!saveDisplaySettings()) {result.success = false; result.httpCode = 503; strncpy(result.message, "Applied temporarily; storage failed", sizeof(result.message)-1);}
    } else if (action == "sync") configTzTime(cfg.tz.c_str(), NTP_SERVER_1, NTP_SERVER_2);
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(Integration::deliveryCode(results, count), "application/json", Gateway::Registry::formatDispatchResults(results, count));
}

void apiControlRoute() {
  corsHeaders();
  if (server.hasArg("_token") ? !authorized() : !integrationAuthorized()) return;
  controlDispatch(server.arg("command"), "all");
}

void messageRoute(bool integration) {
  if (integration ? !integrationAuthorized() : !authorized()) return;
  controlDispatch("message", "local");
}

// Gateway Management Routes
void gatewayClocksRoute() {
  corsHeaders("GET, OPTIONS");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", gatewayRegistry.toJson(true));
}

void gatewayDiscoverRoute() {
  if (!authorized()) return;
  int n = MDNS.queryService("retroclock", "tcp");
  if (n <= 0) n = MDNS.queryService("http", "tcp");

  String json = "{\"status\":\"ok\",\"count\":" + String(n) + ",\"discovered\":[";
  int added = 0;
  for (int i = 0; i < n; ++i) {
    String host = MDNS.hostname(i);
    String ip = MDNS.IP(i).toString();
    if (host == clockHostname || ip == WiFi.localIP().toString()) continue; // Skip self

    if (added > 0) json += ",";
    json += "{\"hostname\":\"" + host + "\",\"ip\":\"" + ip + "\",\"mac\":\"\"}";
    added++;
  }
  json += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void gatewayEnrollRoute() {
  if (!authorized()) return;
  String host = server.arg("host");
  String name = server.arg("name");
  String mac = server.arg("mac");
  String ip = server.arg("ip");
  String key = server.arg("key");

  if (!ip.length() && host.length()) ip = host;
  if (!key.length() && ip.length()) {
    // Auto-fetch key and MAC from peer clock
    WiFiClient client;
    HTTPClient http;
    http.begin(client, "http://" + ip + "/api/enroll");
    http.setTimeout(1500);
    int code = http.POST("");
    if (code == 200) {
      String body = http.getString();
      int kIdx = body.indexOf("\"key\":\"");
      if (kIdx >= 0) {
        int kEnd = body.indexOf("\"", kIdx + 7);
        if (kEnd > kIdx) key = body.substring(kIdx + 7, kEnd);
      }
      int mIdx = body.indexOf("\"mac\":\"");
      if (mIdx >= 0) {
        int mEnd = body.indexOf("\"", mIdx + 7);
        if (mEnd > mIdx && !mac.length()) mac = body.substring(mIdx + 7, mEnd);
      }
      int hIdx = body.indexOf("\"hostname\":\"");
      if (hIdx >= 0) {
        int hEnd = body.indexOf("\"", hIdx + 12);
        if (hEnd > hIdx && !host.length()) host = body.substring(hIdx + 12, hEnd);
      }
    }
    http.end();
  }

  if (!mac.length()) mac = host;
  if (!name.length()) name = host;

  if (gatewayRegistry.enrollOrUpdate(mac.c_str(), name.c_str(), host.c_str(), ip.c_str(), key.c_str())) {
    if (storageReady) {
      prefs.putString("peers", gatewayRegistry.serializeNvs());
    }
    reply(200, "Clock enrolled into gateway registry: " + name);
  } else {
    reply(400, "Could not enroll clock; registry limit reached or invalid arguments.");
  }
}

void gatewayRemoveRoute() {
  if (!authorized()) return;
  String mac = server.arg("mac");
  if (gatewayRegistry.remove(mac.c_str())) {
    if (storageReady) {
      prefs.putString("peers", gatewayRegistry.serializeNvs());
    }
    reply(200, "Clock removed from registry.");
  } else {
    reply(400, "Could not remove clock; local clock cannot be removed.");
  }
}

void nameRoute() {
  corsHeaders();
  if (!server.hasArg("_token") && !integrationAuthorized()) return;
  if (server.hasArg("_token") && !authorized()) return;
  String newName = server.arg("name");
  newName.trim();
  if (!newName.length() || newName.length() > 32) {
    reply(400, "Enter friendly name (1 to 32 characters).");
    return;
  }
  clockFriendlyName = newName;
  if (storageReady) {
    prefs.putString("name", clockFriendlyName);
  }
  refreshMdnsHostname();
  reply(200, "Clock name updated to: " + clockFriendlyName + " (http://" + clockHostname + ".local)");
}

void gatewayNameRoute() {
  if (!authorized()) return;
  String mac = server.arg("mac");
  String newName = server.arg("name");
  newName.trim();
  if (!newName.length() || newName.length() > 32) {
    reply(400, "Enter friendly name (1 to 32 characters).");
    return;
  }
  if (mac == clockMacStr || mac == "local") {
    clockFriendlyName = newName;
    if (storageReady) prefs.putString("name", clockFriendlyName);
    refreshMdnsHostname();
    reply(200, "Clock name updated to: " + clockFriendlyName + " (http://" + clockHostname + ".local)");
    return;
  }
  int idx = gatewayRegistry.findByMac(mac.c_str());
  if (idx < 0) {
    reply(404, "Clock not found in registry.");
    return;
  }
  gatewayRegistry.setFriendlyName(mac.c_str(), newName.c_str());
  if (storageReady) prefs.putString("peers", gatewayRegistry.serializeNvs());
  const Gateway::ClockDevice* dev = gatewayRegistry.get(idx);
  if (dev) {
    Gateway::DispatchResult res;
    sendToPeer(*dev, "/api/name", "name=" + newName, res);
  }
  reply(200, "Renamed to: " + newName);
}

void gatewaySendRoute() {
  if (!authorized()) return;
  controlDispatch("message", "all");
}

void gatewayAnimationRoute() {
  if (!authorized()) return;
  controlDispatch("animation", "all");
}

void gatewayBrightnessRoute() {
  if (!authorized()) return;
  controlDispatch("brightness", "all");
}

void gatewayDisplayRoute() {
  if (!authorized()) return;
  String targets = server.hasArg("target") ? server.arg("target") : (server.hasArg("targets") ? server.arg("targets") : "all");

  String payload = "";
  for (int i = 0; i < server.args(); ++i) {
    String n = server.argName(i);
    if (n != "target" && n != "targets" && n != "_token") {
      if (payload.length() > 0) payload += "&";
      payload += n + "=" + server.arg(i);
    }
  }

  Gateway::DispatchResult results[Gateway::MAX_CLOCKS];
  size_t resultCount = 0;

  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    const Gateway::ClockDevice* dev = gatewayRegistry.get(i);
    if (!dev) continue;

    bool match = (targets == "all") || (targets == "local" && dev->isLocal) || (targets.indexOf(dev->mac) >= 0);
    if (match) {
      if (dev->isLocal) {
        displayRoute(false);
        strncpy(results[resultCount].mac, dev->mac, sizeof(results[resultCount].mac) - 1);
        strncpy(results[resultCount].name, dev->name, sizeof(results[resultCount].name) - 1);
        results[resultCount].success = true;
        results[resultCount].httpCode = 200;
        strncpy(results[resultCount].message, "Display updated locally", sizeof(results[resultCount].message) - 1);
        resultCount++;
      } else {
        sendToPeer(*dev, "/api/settings", payload, results[resultCount++]);
      }
    }
  }

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", Gateway::Registry::formatDispatchResults(results, resultCount));
}

void gatewaySyncRoute() {
  if (!authorized()) return;
  String targets = server.hasArg("targets") ? server.arg("targets") : (server.hasArg("target") ? server.arg("target") : "all");

  Gateway::DispatchResult results[Gateway::MAX_CLOCKS];
  size_t resultCount = 0;

  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    const Gateway::ClockDevice* dev = gatewayRegistry.get(i);
    if (!dev) continue;

    bool match = (targets == "all") || (targets == "local" && dev->isLocal) || (targets.indexOf(dev->mac) >= 0);
    if (match) {
      if (dev->isLocal) {
        configTzTime(cfg.tz.c_str(), NTP_SERVER_1, NTP_SERVER_2);
        strncpy(results[resultCount].mac, dev->mac, sizeof(results[resultCount].mac) - 1);
        strncpy(results[resultCount].name, dev->name, sizeof(results[resultCount].name) - 1);
        results[resultCount].success = true;
        results[resultCount].httpCode = 200;
        strncpy(results[resultCount].message, "Local time sync initiated", sizeof(results[resultCount].message) - 1);
        resultCount++;
      } else {
        sendToPeer(*dev, "/api/sync", "", results[resultCount++]);
      }
    }
  }

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", Gateway::Registry::formatDispatchResults(results, resultCount));
}

void gatewayReminderRoute() {
  if (!authorized()) return;
  String targets = server.hasArg("targets") ? server.arg("targets") : (server.hasArg("target") ? server.arg("target") : "all");

  int start, end, interval;
  const String text = server.arg("reminderText");
  const bool enabled = server.hasArg("reminderEnabled");

  if (!minuteArg("reminderStart", start) || !minuteArg("reminderEnd", end) || start >= end) {
    reply(400, "Enter a same-day start and end time; end must be after start.");
    return;
  }
  if (!integerArg("reminderInterval", 10000, interval) || interval < 500 || !TextCore::validText(text.c_str(), text.length())) {
    reply(400, "Use printable ASCII text (1–160 characters) and an interval of 500–10000 milliseconds.");
    return;
  }

  String payload = "reminderText=" + text + "&reminderStart=" + server.arg("reminderStart") + "&reminderEnd=" + server.arg("reminderEnd") + "&reminderInterval=" + String(interval) + (enabled ? "&reminderEnabled=1" : "");
  if (server.hasArg("reminderJump")) payload += "&reminderJump=" + server.arg("reminderJump");
  if (server.hasArg("reminderJumpBri")) payload += "&reminderJumpBri=" + server.arg("reminderJumpBri");
  if (server.hasArg("reminderSpeed")) payload += "&reminderSpeed=" + server.arg("reminderSpeed");

  Gateway::DispatchResult results[Gateway::MAX_CLOCKS];
  size_t resultCount = 0;

  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    const Gateway::ClockDevice* dev = gatewayRegistry.get(i);
    if (!dev) continue;

    bool match = (targets == "all") || (targets == "local" && dev->isLocal) || (targets.indexOf(dev->mac) >= 0);
    if (match) {
      if (dev->isLocal) {
        if (storageReady) {
          const String saved = String(enabled ? "1" : "0") + "|" + String(start) + "|" + String(end) + "|" + String(interval) + "|" + text;
          prefs.putString("reminder", saved);
        }
        reminder.enabled = enabled;
        reminder.start = start;
        reminder.end = end;
        reminder.interval = interval;
        reminder.text = text;
        if (server.hasArg("reminderSpeed")) {
          int spd = server.arg("reminderSpeed").toInt();
          if (spd >= 20 && spd <= 200) {
            reminder.speed = spd;
            if (storageReady) prefs.putUShort("rem_spd", reminder.speed);
          }
        }
        if (server.hasArg("reminderJump")) {
          reminder.jump = (server.arg("reminderJump") == "1" || server.arg("reminderJump") == "true");
          if (storageReady) prefs.putBool("rem_jump", reminder.jump);
        }
        if (server.hasArg("reminderJumpBri")) {
          int v = server.arg("reminderJumpBri").toInt();
          if (v >= 0 && v <= 15) {
            reminder.jumpBrightness = v;
            if (storageReady) prefs.putUChar("rem_bri", reminder.jumpBrightness);
          }
        }
        reminderSequencer.stop();
        reminderDismissed = false;
        if (reminderTestActive) {
          sequencedMessage.stop();
          textMessage.stop();
          activeText = "";
          reminderTestActive = false;
        }
        renderDisplay();
        strncpy(results[resultCount].mac, dev->mac, sizeof(results[resultCount].mac) - 1);
        strncpy(results[resultCount].name, dev->name, sizeof(results[resultCount].name) - 1);
        results[resultCount].success = true;
        results[resultCount].httpCode = 200;
        strncpy(results[resultCount].message, "Reminder saved locally", sizeof(results[resultCount].message) - 1);
        resultCount++;
      } else {
        sendToPeer(*dev, "/api/reminder", payload, results[resultCount++]);
      }
    }
  }

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", Gateway::Registry::formatDispatchResults(results, resultCount));
}

void brightnessScheduleRoute(bool integration) {
  if (integration ? !integrationAuthorized() : !authorized()) return;
  if (server.hasArg("enabled")) {
    brightSched.enabled = (server.arg("enabled") == "1" || server.arg("enabled") == "true");
  }
  if (server.hasArg("mode")) {
    brightSched.mode = server.arg("mode").toInt();
  }
  if (server.hasArg("dayBri")) {
    int v = server.arg("dayBri").toInt();
    if (v >= 0 && v <= 15) brightSched.dayBrightness = v;
  }
  if (server.hasArg("nightBri")) {
    int v = server.arg("nightBri").toInt();
    if (v >= 0 && v <= 15) brightSched.nightBrightness = v;
  }
  if (server.hasArg("dayTime")) {
    int m = 0;
    if (server.arg("dayTime").indexOf(':') >= 0) {
      minuteArg("dayTime", m);
    } else {
      m = server.arg("dayTime").toInt();
    }
    if (m >= 0 && m < 1440) brightSched.dayTime = m;
  }
  if (server.hasArg("nightTime")) {
    int m = 0;
    if (server.arg("nightTime").indexOf(':') >= 0) {
      minuteArg("nightTime", m);
    } else {
      m = server.arg("nightTime").toInt();
    }
    if (m >= 0 && m < 1440) brightSched.nightTime = m;
  }
  if (server.hasArg("sunriseOffset")) {
    int off = server.arg("sunriseOffset").toInt();
    if (off >= -240 && off <= 240) brightSched.sunriseOffset = off;
  }
  if (server.hasArg("sunsetOffset")) {
    int off = server.arg("sunsetOffset").toInt();
    if (off >= -240 && off <= 240) brightSched.sunsetOffset = off;
  }
  if (server.hasArg("lat")) {
    float l = server.arg("lat").toFloat();
    if (l >= -90.0f && l <= 90.0f) brightSched.latitude = l;
  }
  if (server.hasArg("lon")) {
    float l = server.arg("lon").toFloat();
    if (l >= -180.0f && l <= 180.0f) brightSched.longitude = l;
  }
  if (server.hasArg("reminderJump")) {
    reminder.jump = (server.arg("reminderJump") == "1" || server.arg("reminderJump") == "true");
  }
  if (server.hasArg("reminderJumpBri")) {
    int v = server.arg("reminderJumpBri").toInt();
    if (v >= 0 && v <= 15) reminder.jumpBrightness = v;
  }
  saveBrightnessSchedule();
  renderDisplay();
  reply(200, "Brightness schedule updated.");
}

void gatewayBrightnessScheduleRoute() {
  if (!authorized()) return;
  String targets = server.hasArg("targets") ? server.arg("targets") : (server.hasArg("target") ? server.arg("target") : "all");

  String payload = "";
  for (int i = 0; i < server.args(); ++i) {
    String n = server.argName(i);
    if (n != "target" && n != "targets" && n != "_token") {
      if (payload.length() > 0) payload += "&";
      payload += n + "=" + server.arg(i);
    }
  }

  Gateway::DispatchResult results[Gateway::MAX_CLOCKS];
  size_t resultCount = 0;

  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    const Gateway::ClockDevice* dev = gatewayRegistry.get(i);
    if (!dev) continue;

    bool match = (targets == "all") || (targets == "local" && dev->isLocal) || (targets.indexOf(dev->mac) >= 0);
    if (match) {
      if (dev->isLocal) {
        brightnessScheduleRoute(false);
        strncpy(results[resultCount].mac, dev->mac, sizeof(results[resultCount].mac) - 1);
        strncpy(results[resultCount].name, dev->name, sizeof(results[resultCount].name) - 1);
        results[resultCount].success = true;
        results[resultCount].httpCode = 200;
        strncpy(results[resultCount].message, "Schedule updated locally", sizeof(results[resultCount].message) - 1);
        resultCount++;
      } else {
        sendToPeer(*dev, "/api/schedule/brightness", payload, results[resultCount++]);
      }
    }
  }

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", Gateway::Registry::formatDispatchResults(results, resultCount));
}

void countdownRoute(bool integration) {
  if (integration ? !integrationAuthorized() : !authorized()) return;

  if (server.hasArg("enabled") || server.hasArg("cdEnabled")) {
    String val = server.hasArg("enabled") ? server.arg("enabled") : server.arg("cdEnabled");
    countdown.enabled = (val == "1" || val == "true");
  }
  if (server.hasArg("name") || server.hasArg("cdName")) {
    String n = server.hasArg("name") ? server.arg("name") : server.arg("cdName");
    n.trim();
    if (n.length() > 0 && n.length() <= 32) {
      countdown.name = CountdownCore::sanitizeAscii(n);
    }
  }
  if (server.hasArg("month") || server.hasArg("cdMonth")) {
    int m = (server.hasArg("month") ? server.arg("month") : server.arg("cdMonth")).toInt();
    if (m >= 1 && m <= 12) countdown.month = m;
  }
  if (server.hasArg("day") || server.hasArg("cdDay")) {
    int d = (server.hasArg("day") ? server.arg("day") : server.arg("cdDay")).toInt();
    if (d >= 1 && d <= 31) countdown.day = d;
  }
  if (server.hasArg("year") || server.hasArg("cdYear")) {
    int y = (server.hasArg("year") ? server.arg("year") : server.arg("cdYear")).toInt();
    if (y >= 0 && y <= 2099) countdown.year = y;
  }
  if (server.hasArg("excited") || server.hasArg("cdExcited")) {
    String msg = server.hasArg("excited") ? server.arg("excited") : server.arg("cdExcited");
    msg.trim();
    if (msg.length() > 0 && msg.length() <= 48) {
      countdown.excitedMessage = CountdownCore::sanitizeAscii(msg);
    }
  }
  if (server.hasArg("reminder") || server.hasArg("cdReminder")) {
    String val = server.hasArg("reminder") ? server.arg("reminder") : server.arg("cdReminder");
    countdown.includeInReminder = (val == "1" || val == "true");
  }
  if (server.hasArg("mode") || server.hasArg("cdMode")) {
    int m = (server.hasArg("mode") ? server.arg("mode") : server.arg("cdMode")).toInt();
    if (m == 0 || m == 1) countdown.reminderMode = m;
  }

  saveCountdownSettings();
  renderDisplay();
  reply(200, "Countdown settings saved.");
}

void gatewayCountdownRoute() {
  if (!authorized()) return;
  String targets = server.hasArg("targets") ? server.arg("targets") : (server.hasArg("target") ? server.arg("target") : "all");

  String payload = "";
  for (int i = 0; i < server.args(); ++i) {
    String n = server.argName(i);
    if (n != "target" && n != "targets" && n != "_token") {
      if (payload.length() > 0) payload += "&";
      payload += n + "=" + server.arg(i);
    }
  }

  Gateway::DispatchResult results[Gateway::MAX_CLOCKS];
  size_t resultCount = 0;

  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    const Gateway::ClockDevice* dev = gatewayRegistry.get(i);
    if (!dev) continue;

    bool match = (targets == "all") || (targets == "local" && dev->isLocal) || (targets.indexOf(dev->mac) >= 0);
    if (match) {
      if (dev->isLocal) {
        countdownRoute(false);
        strncpy(results[resultCount].mac, dev->mac, sizeof(results[resultCount].mac) - 1);
        strncpy(results[resultCount].name, dev->name, sizeof(results[resultCount].name) - 1);
        results[resultCount].success = true;
        results[resultCount].httpCode = 200;
        strncpy(results[resultCount].message, "Countdown updated locally", sizeof(results[resultCount].message) - 1);
        resultCount++;
      } else {
        sendToPeer(*dev, "/api/countdown", payload, results[resultCount++]);
      }
    }
  }

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", Gateway::Registry::formatDispatchResults(results, resultCount));
}

void gatewayCountdownBroadcastRoute() {
  if (!authorized()) return;
  String targets = server.hasArg("targets") ? server.arg("targets") : (server.hasArg("target") ? server.arg("target") : "all");

  const time_t now = time(nullptr);
  const bool valid = now >= 1704067200;
  struct tm local = {};
  if (valid) localtime_r(&now, &local);

  int days = CountdownCore::getDaysRemaining(countdown, local);
  String cdMsg = CountdownCore::formatCountdownMessage(countdown, days);

  String payload = "target=local&command=message&mode=text&text=" + Integration::formEncode(cdMsg.c_str()) + "&speed=80&duration=15&interval=1000";

  Gateway::DispatchResult results[Gateway::MAX_CLOCKS];
  size_t resultCount = 0;

  for (size_t i = 0; i < gatewayRegistry.size(); ++i) {
    const Gateway::ClockDevice* dev = gatewayRegistry.get(i);
    if (!dev) continue;

    bool match = (targets == "all") || (targets == "local" && dev->isLocal) || (targets.indexOf(dev->mac) >= 0);
    if (match) {
      if (dev->isLocal) {
        executeLocalMessage("text", cdMsg, 80, 15, 1000);
        strncpy(results[resultCount].mac, dev->mac, sizeof(results[resultCount].mac) - 1);
        strncpy(results[resultCount].name, dev->name, sizeof(results[resultCount].name) - 1);
        results[resultCount].success = true;
        results[resultCount].httpCode = 200;
        strncpy(results[resultCount].message, "Broadcasting countdown locally", sizeof(results[resultCount].message) - 1);
        resultCount++;
      } else {
        sendToPeer(*dev, "/api/control", payload, results[resultCount++]);
      }
    }
  }

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", Gateway::Registry::formatDispatchResults(results, resultCount));
}

// Animation Routes
void apiAnimationRoute() {
  corsHeaders();
  if (server.hasArg("_token") ? !authorized() : !integrationAuthorized()) return;
  controlDispatch("animation", "local");
}

void apiAnimationListRoute() {
  corsHeaders("GET, OPTIONS");
  String json = "[";
  for (int i = 0; i < 16; ++i) {
    if (i > 0) json += ",";
    char slotId[4];
    snprintf(slotId, sizeof(slotId), "%02d", i + 1);
    json += "{\"id\":\"" + String(slotId) + "\",\"name\":\"" + String(slots[i].name) + "\",\"fps\":" + String(slots[i].fps) + ",\"loop\":" + (slots[i].loop ? "true" : "false") + ",\"frameCount\":" + String(slots[i].frameCount) + "}";
  }
  json += "]";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

static inline int b64CharVal(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

static size_t decodeBase64ToFile(const String& b64, File& outFile) {
  size_t len = b64.length();
  size_t written = 0;
  uint32_t val = 0;
  int bits = 0;
  uint8_t outBuf[256];
  size_t outLen = 0;

  for (size_t i = 0; i < len; ++i) {
    char c = b64[i];
    if (c == '=' || c == '\r' || c == '\n' || c == ' ') continue;
    int v = b64CharVal(c);
    if (v < 0) continue;
    val = (val << 6) | v;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      outBuf[outLen++] = uint8_t((val >> bits) & 0xFF);
      if (outLen >= sizeof(outBuf)) {
        outFile.write(outBuf, outLen);
        written += outLen;
        outLen = 0;
      }
    }
  }
  if (outLen > 0) {
    outFile.write(outBuf, outLen);
    written += outLen;
  }
  return written;
}

void apiAnimationSlotRoute() {
  corsHeaders("GET, OPTIONS");
  String id = server.arg("id");
  int slotIdx = id.toInt() - 1;
  if (slotIdx < 0 || slotIdx >= 16) {
    server.send(400, "text/plain", "Invalid slot ID");
    return;
  }

  char fsPath[24];
  snprintf(fsPath, sizeof(fsPath), "/anim_%02d.bin", slotIdx + 1);
  if (fsMounted && LittleFS.exists(fsPath)) {
    File f = LittleFS.open(fsPath, "r");
    if (f && f.size() >= 30) {
      uint8_t hdr[30];
      if (f.read(hdr, 30) == 30) {
        char animId[4] = {0};
        memcpy(animId, hdr, 2);
        char animName[26] = {0};
        memcpy(animName, hdr + 2, 24);
        uint8_t fps = hdr[27];
        bool loop = (hdr[28] != 0);
        size_t totalFrames = (f.size() - 30) / 32;

        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/plain; charset=utf-8", "");

        String out = "RETROANIM/1\n";
        out += "ID "; out += (animId[0] ? animId : id); out += "\n";
        out += "NAME "; out += (animName[0] ? animName : slots[slotIdx].name); out += "\n";
        out += "FPS "; out += String(fps > 0 ? fps : 2); out += "\n";
        out += "LOOP "; out += loop ? "1\n" : "0\n";
        server.sendContent(out);

        for (size_t fIdx = 0; fIdx < totalFrames; ++fIdx) {
          uint8_t raw[32];
          if (f.read(raw, 32) != 32) break;
          String fText = "FRAME\n";
          for (int r = 0; r < 8; ++r) {
            uint32_t bits = uint32_t(raw[r * 4 + 0]) |
                           (uint32_t(raw[r * 4 + 1]) << 8) |
                           (uint32_t(raw[r * 4 + 2]) << 16) |
                           (uint32_t(raw[r * 4 + 3]) << 24);
            char row[34];
            for (int c = 0; c < 32; ++c) {
              row[c] = (bits & (1U << c)) ? '#' : '.';
            }
            row[32] = '\n';
            row[33] = '\0';
            fText += row;
          }
          fText += "END\n";
          server.sendContent(fText);
        }
        f.close();
        server.sendContent("ENDANIM\n");
        return;
      }
      f.close();
    }
  }

  String text = AnimationCore::serializeText(slots[slotIdx]);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain; charset=utf-8", text);
}

void apiAnimationSaveRoute() {
  if (!authorized()) return;
  String id = server.arg("id");
  int slotIdx = id.toInt() - 1;
  if (slotIdx < 0 || slotIdx >= 16) {
    reply(400, "Invalid slot ID; expected 01 to 16");
    return;
  }

  // 1. High-speed binary upload (base64) from client UI - supports thousands of frames!
  if (server.hasArg("b64")) {
    String b64 = server.arg("b64");
    char fsPath[24];
    snprintf(fsPath, sizeof(fsPath), "/anim_%02d.bin", slotIdx + 1);
    size_t written = 0;
    if (fsMounted) {
      File f = LittleFS.open(fsPath, "w");
      if (f) {
        written = decodeBase64ToFile(b64, f);
        f.close();
      }
    }
    if (written < 30) {
      reply(400, "Failed to write animation data.");
      return;
    }

    uint16_t fc = (written - 30) / 32;
    if (server.hasArg("frameCount")) fc = server.arg("frameCount").toInt();
    slots[slotIdx].frameCount = fc;
    if (server.hasArg("fps")) slots[slotIdx].fps = server.arg("fps").toInt();
    if (server.hasArg("loop")) slots[slotIdx].loop = (server.arg("loop") == "1");
    if (server.hasArg("name")) {
      strncpy(slots[slotIdx].name, server.arg("name").c_str(), sizeof(slots[slotIdx].name) - 1);
      slots[slotIdx].name[sizeof(slots[slotIdx].name) - 1] = '\0';
    }
    snprintf(slots[slotIdx].id, sizeof(slots[slotIdx].id), "%02d", slotIdx + 1);

    reply(200, "Animation saved to slot " + id + ": " + String(slots[slotIdx].name) + " (" + String(fc) + " frames)");
    return;
  }

  // 2. Legacy / script text parsing fallback
  String source = server.arg("source");
  AnimationCore::Animation parsed;
  AnimationCore::ParseError err;
  if (!AnimationCore::parse(source.c_str(), source.length(), parsed, err)) {
    char errMsg[128];
    snprintf(errMsg, sizeof(errMsg), "Parse error (line %d, frame %d, row %d): %s", err.line, err.frame, err.row, err.message);
    reply(400, errMsg);
    return;
  }

  // Always force the ID to match the slot index
  snprintf(parsed.id, sizeof(parsed.id), "%02d", slotIdx + 1);
  slots[slotIdx] = parsed;

  uint8_t bin[2200];
  size_t binLen = AnimationCore::serializeBinary(parsed, bin, sizeof(bin));
  if (binLen > 0) {
    if (fsMounted) {
      char fsPath[24];
      snprintf(fsPath, sizeof(fsPath), "/anim_%02d.bin", slotIdx + 1);
      File f = LittleFS.open(fsPath, "w");
      if (f) {
        f.write(bin, binLen);
        f.close();
      }
    }
    if (binLen <= 1024) {
      char slotKey[12];
      snprintf(slotKey, sizeof(slotKey), "slot_%02d", slotIdx + 1);
      animPrefs.putBytes(slotKey, bin, binLen);
    }
  }
  reply(200, "Animation saved to slot " + id + ": " + String(parsed.name));
}

void apiBrightnessRoute() {
  corsHeaders();
  if (server.hasArg("_token") ? !authorized() : !integrationAuthorized()) return;
  controlDispatch("brightness", "local");
}

void displayRoute(bool integration) {
  if (integration ? !integrationAuthorized() : !authorized()) return;
  int brightness = cfg.brightness, rotation = cfg.rotation, offset = cfg.offset;
  if (server.hasArg("brightness")) {
    if (!integerArg("brightness", 15, brightness)) {
      reply(400, "Invalid brightness (0 to 15).");
      return;
    }
    cfg.brightness = brightness;
    if (brightSched.enabled) {
      if (liveIsDay) {
        brightSched.dayBrightness = brightness;
        if (storageReady) prefs.putUChar("bs_day_bri", brightSched.dayBrightness);
      } else {
        brightSched.nightBrightness = brightness;
        if (storageReady) prefs.putUChar("bs_night_bri", brightSched.nightBrightness);
      }
    }
  }
  if (server.hasArg("rotation")) {
    if (!integerArg("rotation", 3, rotation)) {
      reply(400, "Invalid rotation (0 to 3).");
      return;
    }
    cfg.rotation = rotation;
  }
  if (server.hasArg("offset")) {
    const String value = server.arg("offset");
    if (value != "-2" && value != "-1" && value != "0" && value != "1" && value != "2") {
      reply(400, "Position must be -2 to 2 pixels.");
      return;
    }
    offset = value.toInt();
    cfg.offset = offset;
  }
  if (server.hasArg("tz")) {
    String tz = server.arg("tz");
    tz.trim();
    if (!tz.length() || tz.length() > 79) {
      reply(400, "Enter a POSIX timezone rule, up to 79 characters.");
      return;
    }
    for (size_t i = 0; i < tz.length(); ++i) {
      if (!strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789<>+-,.:/", tz[i])) {
        reply(400, "Invalid character in timezone rule.");
        return;
      }
    }
    cfg.tz = tz;
    setenv("TZ", cfg.tz.c_str(), 1);
    tzset();
  }

  if (server.hasArg("on")) cfg.on = (server.arg("on") != "0" && server.arg("on") != "false");
  if (server.hasArg("h24")) cfg.h24 = (server.arg("h24") != "0" && server.arg("h24") != "false");
  if (server.hasArg("zero")) cfg.zero = (server.arg("zero") != "0" && server.arg("zero") != "false");
  if (server.hasArg("blink")) cfg.blink = (server.arg("blink") != "0" && server.arg("blink") != "false");
  if (server.hasArg("reverse")) cfg.reverse = (server.arg("reverse") != "0" && server.arg("reverse") != "false");
  if (server.hasArg("mx")) cfg.mx = (server.arg("mx") != "0" && server.arg("mx") != "false");
  if (server.hasArg("my")) cfg.my = (server.arg("my") != "0" && server.arg("my") != "false");

  matrix.control(MD_MAX72XX::INTENSITY, cfg.brightness);
  matrix.control(MD_MAX72XX::SHUTDOWN, cfg.on ? MD_MAX72XX::OFF : MD_MAX72XX::ON);
  forceDisplayRedraw = true;
  renderDisplay();

  if (!saveDisplaySettings()) {
    reply(503, "Applied temporarily, but persistent storage failed.");
    return;
  }
  reply(200, "Display settings applied and saved.");
}

bool minuteArg(const char* name, int& result) {
  const String value = server.arg(name);
  if (value.length() != 5 || value[2] != ':') return false;
  for (int i : {0, 1, 3, 4}) if (value[i] < '0' || value[i] > '9') return false;
  int hour = value.substring(0, 2).toInt(), minute = value.substring(3, 5).toInt();
  if (hour > 23 || minute > 59) return false;
  result = hour * 60 + minute;
  return true;
}

void reminderRoute(bool integration) {
  if (integration ? !integrationAuthorized() : !authorized()) return;
  int start, end, interval;
  const String text = server.arg("reminderText");
  const bool enabled = server.hasArg("reminderEnabled");

  if (!minuteArg("reminderStart", start) || !minuteArg("reminderEnd", end) || start >= end) {
    reply(400, "Enter a same-day start and end time; end must be after start.");
    return;
  }
  if (!integerArg("reminderInterval", 10000, interval) || interval < 500 || !TextCore::validText(text.c_str(), text.length())) {
    reply(400, "Use printable ASCII text (1–160 characters) and an interval of 500–10000 milliseconds.");
    return;
  }
  if (!storageReady) {
    reply(503, "Reminder not changed: persistent storage is unavailable.");
    return;
  }
  const String saved = String(enabled ? "1" : "0") + "|" + String(start) + "|" + String(end) + "|" + String(interval) + "|" + text;
  if (prefs.putString("reminder", saved) != saved.length() || prefs.getString("reminder", "") != saved) {
    reply(503, "Could not save the reminder.");
    return;
  }
  reminder.enabled = enabled;
  reminder.start = start;
  reminder.end = end;
  reminder.interval = interval;
  reminder.text = text;
  if (server.hasArg("reminderJump")) {
    reminder.jump = (server.arg("reminderJump") == "1" || server.arg("reminderJump") == "true");
    if (storageReady) prefs.putBool("rem_jump", reminder.jump);
  }
  if (server.hasArg("reminderJumpBri")) {
    int v = server.arg("reminderJumpBri").toInt();
    if (v >= 0 && v <= 15) {
      reminder.jumpBrightness = v;
      if (storageReady) prefs.putUChar("rem_bri", reminder.jumpBrightness);
    }
  }
  if (server.hasArg("reminderSpeed")) {
    int spd = server.arg("reminderSpeed").toInt();
    if (spd >= 20 && spd <= 200) {
      reminder.speed = spd;
      if (storageReady) prefs.putUShort("rem_spd", reminder.speed);
    }
  }
  reminderSequencer.stop();
  reminderDismissed = false;
  if (reminderTestActive) {
    sequencedMessage.stop();
    textMessage.stop();
    activeText = "";
    reminderTestActive = false;
  }
  renderDisplay();
  reply(200, enabled ? "Weekday reminder saved and enabled. Uses clock's timezone." : "Weekday reminder saved and disabled.");
}

void reminderTestRoute() {
  if (!authorized()) return;
  if (reminderTestActive) {
    sequencedMessage.stop();
    textMessage.stop();
    activeText = "";
    reminderTestActive = false;
    renderDisplay();
    reply(200, "Reminder test stopped.");
    return;
  }
  const time_t now = time(nullptr);
  const bool valid = now >= 1704067200;
  struct tm local = {};
  if (valid) localtime_r(&now, &local);
  activeText = CountdownCore::buildReminderText(reminder.text, countdown, local, valid);
  alternateMessage = true;
  cycleIntervalMs = reminder.interval;
  reminderTestActive = true;
  animationPlayer.stop();
  auto glyph = [](uint8_t c, uint8_t* data) -> uint8_t { return matrix.getChar(c, 8, data); };
  sequencedMessage.setSlots(slots, 16);
  sequencedMessage.start(activeText.c_str(), true, reminder.speed, 0, cycleIntervalMs, millis(), glyph);
  renderDisplay();
  reply(200, cfg.on ? "Reminder test started. Tap Stop reminder test to return to clock." : "Reminder test started, but the display is off. Turn it on to see the test.");
}

void wifiRoute() {
  if (!authorized()) return;
  String ssid = server.arg("ssid"), password = server.arg("password");
  if (!ssid.length() || ssid.length() > 32 || password.length() > 63) {
    reply(400, "SSID must be 1–32 bytes; password at most 63 bytes.");
    return;
  }
  if (server.hasArg("open")) password = "";
  else if (!password.length() && ssid == cfg.ssid) password = cfg.password;
  else if (password.length() < 8) {
    reply(400, "Enter network password, or select a network with no password.");
    return;
  }
  if (!storageReady) {
    reply(503, "Persistent storage unavailable; Wi-Fi was not changed.");
    return;
  }
  if (prefs.putString("ssid", ssid) != ssid.length()) {
    reply(503, "Could not save Wi-Fi settings.");
    return;
  }
  prefs.putString("pass", password);
  if (!prefs.isKey("pass") || prefs.getString("pass", "") != password) {
    reply(503, "Could not save Wi-Fi password.");
    return;
  }
  cfg.ssid = ssid;
  cfg.password = password;
  reply(200, "Wi-Fi saved. Connecting… If needed, reconnect to setup network (192.168.4.1).");
  pendingWiFi = true;
  pendingAt = millis() + 800;
}

// USB setup protocol. Credentials are never printed; commands are newline-delimited
// and text fields are hex-encoded UTF-8 so network names cannot break framing.
static bool usbDecode(const String& encoded, String& out) {
  if (encoded.length() % 2) return false;
  out = "";
  for (unsigned i = 0; i < encoded.length(); i += 2) {
    char a = encoded[i], b = encoded[i + 1];
    auto digit = [](char c) -> int { if (c >= '0' && c <= '9') return c - '0'; if (c >= 'a' && c <= 'f') return c - 'a' + 10; if (c >= 'A' && c <= 'F') return c - 'A' + 10; return -1; };
    int hi = digit(a), lo = digit(b);
    if (hi < 0 || lo < 0 || (hi == 0 && lo == 0)) return false;
    out += char((hi << 4) | lo);
  }
  return true;
}

static void usbSetupCommand(const String& line) {
  if (line == "RC1 HELLO") {
    Serial.println("RC1 {\"type\":\"hello\",\"version\":1}");
  } else if (line == "RC1 SCAN") {
    if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
    int count = WiFi.scanNetworks(false, true);
    if (count < 0) { Serial.println("RC1 {\"type\":\"error\",\"message\":\"Wi-Fi scan failed\"}"); return; }
    for (int i = 0; i < count && i < 40; ++i) {
      if (!WiFi.SSID(i).length()) continue;
      Serial.print("RC1 {\"type\":\"network\",\"ssid\":");
      Serial.print(quoteJson(WiFi.SSID(i)));
      Serial.printf(",\"rssi\":%d,\"open\":%s}\n", WiFi.RSSI(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false");
    }
    WiFi.scanDelete();
    Serial.println("RC1 {\"type\":\"scanDone\"}");
  } else if (line == "RC1 STATUS") {
    bool connected = WiFi.status() == WL_CONNECTED;
    Serial.print("RC1 {\"type\":\"status\",\"connected\":"); Serial.print(connected ? "true" : "false");
    Serial.print(",\"ip\":"); Serial.print(quoteJson(connected ? WiFi.localIP().toString() : String("")));
    Serial.print(",\"hostname\":"); Serial.print(quoteJson(clockHostname)); Serial.println("}");
  } else if (line.startsWith("RC1 SET ")) {
    int a = line.indexOf(' ', 8), b = a < 0 ? -1 : line.indexOf(' ', a + 1);
    String name, ssid, password;
    if (a < 0 || b < 0 || !usbDecode(line.substring(8, a), name) || !usbDecode(line.substring(a + 1, b), ssid) || !usbDecode(line.substring(b + 1), password)) {
      Serial.println("RC1 {\"type\":\"error\",\"message\":\"Invalid setup data\"}"); return;
    }
    name.trim();
    if (!name.length() || name.length() > 32 || !ssid.length() || ssid.length() > 32 || password.length() > 63 || (password.length() && password.length() < 8)) {
      Serial.println("RC1 {\"type\":\"error\",\"message\":\"Check name, network and password lengths\"}"); return;
    }
    if (!storageReady || prefs.putString("name", name) != name.length() || prefs.putString("ssid", ssid) != ssid.length()) {
      Serial.println("RC1 {\"type\":\"error\",\"message\":\"Could not save settings\"}"); return;
    }
    prefs.putString("pass", password);
    if (!prefs.isKey("pass") || prefs.getString("pass", "") != password) {
      Serial.println("RC1 {\"type\":\"error\",\"message\":\"Could not save password\"}"); return;
    }
    clockFriendlyName = name; cfg.ssid = ssid; cfg.password = password;
    refreshMdnsHostname(); pendingWiFi = true; pendingAt = millis() + 500;
    Serial.println("RC1 {\"type\":\"saved\"}");
  }
}

void serviceUsbSetup() {
  static String line;
  static bool overflow = false;
  while (Serial.available()) {
    char c = char(Serial.read());
    if (c == '\n') {
      if (!overflow) { if (line.endsWith("\r")) line.remove(line.length() - 1); usbSetupCommand(line); }
      line = ""; overflow = false;
    } else if (!overflow) {
      if (line.length() < 300) line += c;
      else { line = ""; overflow = true; }
    }
  }
}

void setup() {
  Serial.begin(115200);

  // Derive unique MAC string from eFuse
  uint64_t mac = ESP.getEfuseMac();
  snprintf(clockMacStr, sizeof(clockMacStr), "%02x:%02x:%02x:%02x:%02x:%02x",
           uint8_t(mac), uint8_t(mac >> 8), uint8_t(mac >> 16),
           uint8_t(mac >> 24), uint8_t(mac >> 32), uint8_t(mac >> 40));

  char name[32];
  snprintf(name, sizeof(name), "RetroClock-%04X", unsigned((mac >> 24) & 0xFFFF));
  apName = name;
  char host[24];
  snprintf(host, sizeof(host), "retro-clock-%04x", unsigned(mac & 0xFFFF));
  clockHostname = host;

  char token[25];
  snprintf(token, sizeof(token), "%08lx%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random(), (unsigned long)esp_random());
  csrfToken = token;
  clockBootId = String(esp_random(), HEX);

  loadSettings();
  clockHostname = sanitizeHostname(clockFriendlyName);
  if (storageReady && prefs.getUChar("driver", 0) != 1 && saveDisplaySettings()) {
    prefs.putUChar("driver", 1);
  }

  // Register local clock in registry
  gatewayRegistry.setLocalClock(clockMacStr, clockFriendlyName.c_str(), clockHostname.c_str(), WiFi.localIP().toString().c_str(), apiKey.c_str());

  setenv("TZ", cfg.tz.c_str(), 1);
  tzset();
  initDisplay();
  initTouch();
  fsMounted = LittleFS.begin(true);
  Smoker::begin(fsMounted, mac);
  Printer::begin(prefs, storageReady);
  initAnimationSlots();
  {
    AppEngine::HostCallbacks hcb{};
    hcb.scrollText = [](const char* t, uint16_t spd, uint16_t dur) {
      executeLocalMessage(dur == 0 ? "once" : "text", String(t), spd, dur, 1000);
    };
    hcb.showText = [](const char* t, uint16_t dur) { executeLocalMessage("text", String(t), 45, dur, 1000); };
    hcb.playAnim = [](uint8_t slot) {
      if (slot >= 1 && slot <= 16) {
        sequencedMessage.stop();
        animationPlayer.start(&slots[slot - 1], millis());
        renderDisplay();
      }
    };
    hcb.setBrightness = [](uint8_t b) {
      cfg.brightness = b;
      if (storageReady) prefs.putUChar("bright", b);
      renderDisplay();
    };
    hcb.getBrightness = []() -> uint8_t { return cfg.brightness; };
    hcb.getTime = [](struct tm& localOut, bool& validOut) -> bool {
      time_t now = time(nullptr);
      validOut = now >= 1704067200;
      if (validOut) localtime_r(&now, &localOut);
      return validOut;
    };
    hcb.glyph = [](uint8_t c, uint8_t* data) -> uint8_t { return matrix.getChar(c, 8, data); };
    hcb.onDisplayRelease = []() { forceDisplayRedraw = true; renderDisplay(); };
    AppEngine::begin(fsMounted, hcb);
  }

  WiFi.persistent(false);
  WiFi.setHostname(clockHostname.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  // Web routes
  Smoker::addRoutes(server, authorized);
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", WEB_UI);
  });
  server.on("/api/status", HTTP_GET, statusRoute);
  server.on("/api/frame", HTTP_GET, [] {
    String s = "{\"on\":" + String(cfg.on ? "true" : "false") + ",\"bri\":" + String(currentHardwareIntensity >= 0 ? currentHardwareIntensity : cfg.brightness) + ",\"frame\":[";
    for (int i = 0; i < 8; ++i) {
      if (i > 0) s += ",";
      s += String((unsigned long)liveFrame[i]);
    }
    s += "]}";
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", s);
  });
  server.on("/api/control", HTTP_POST, apiControlRoute);
  server.on("/api/control", HTTP_OPTIONS, [] {corsHeaders(); server.send(204);});
  server.on("/version", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    String s = "{\"firmware\":\"retro-clock-ha-1\",\"build\":" + quoteJson(CLOCK_BUILD) + ",\"boot_id\":" + quoteJson(clockBootId) + ",\"mac\":" + quoteJson(clockMacStr) + ",\"uptime_ms\":" + String(millis());
    s += ",\"psram_kb\":" + String(ESP.getPsramSize() / 1024U) + ",\"psram_free_kb\":" + String(ESP.getFreePsram() / 1024U);
    s += ",\"heap_free_kb\":" + String(ESP.getFreeHeap() / 1024U) + ",\"flash_mb\":" + String(ESP.getFlashChipSize() / (1024U * 1024U));
    s += ",\"fs_total_kb\":" + String(fsMounted ? (LittleFS.totalBytes() / 1024U) : 0) + ",\"fs_used_kb\":" + String(fsMounted ? (LittleFS.usedBytes() / 1024U) : 0) + "}";
    server.send(200, "application/json", s);
  });
  server.on("/message", HTTP_POST, [] { messageRoute(false); });

  // Integration & Home Assistant endpoints
  server.on("/api/message", HTTP_POST, [] { corsHeaders(); messageRoute(true); });
  server.on("/api/message", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });
  server.on("/api/ping", HTTP_GET, [] {
    corsHeaders("GET, OPTIONS");
    if (!integrationAuthorized()) return;
    String body = "{\"hostname\":" + quoteJson(clockHostname) + ",\"ip\":" + quoteJson(WiFi.localIP().toString()) + ",\"mac\":" + quoteJson(clockMacStr) + "}";
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", body);
  });
  server.on("/api/ping", HTTP_OPTIONS, [] { corsHeaders("GET, OPTIONS"); server.send(204); });

  // Gateway Routes
  server.on("/api/gateway/clocks", HTTP_GET, gatewayClocksRoute);
  server.on("/api/gateway/clocks", HTTP_OPTIONS, [] { corsHeaders("GET, OPTIONS"); server.send(204); });
  server.on("/api/gateway/discover", HTTP_POST, gatewayDiscoverRoute);
  server.on("/api/gateway/enroll", HTTP_POST, gatewayEnrollRoute);
  server.on("/api/gateway/remove", HTTP_POST, gatewayRemoveRoute);
  server.on("/api/gateway/name", HTTP_POST, gatewayNameRoute);
  server.on("/api/gateway/send", HTTP_POST, gatewaySendRoute);
  server.on("/api/gateway/animation", HTTP_POST, gatewayAnimationRoute);
  server.on("/api/gateway/reminder", HTTP_POST, gatewayReminderRoute);
  server.on("/api/gateway/sync", HTTP_POST, gatewaySyncRoute);
  server.on("/api/gateway/display", HTTP_POST, gatewayDisplayRoute);
  server.on("/api/gateway/brightness", HTTP_POST, gatewayBrightnessRoute);
  server.on("/api/gateway/schedule/brightness", HTTP_POST, gatewayBrightnessScheduleRoute);
  server.on("/api/schedule/brightness", HTTP_POST, [] { corsHeaders(); brightnessScheduleRoute(server.hasArg("_token") ? false : true); });
  server.on("/api/schedule/brightness", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });
  server.on("/api/gateway/countdown", HTTP_POST, gatewayCountdownRoute);
  server.on("/api/gateway/countdown/broadcast", HTTP_POST, gatewayCountdownBroadcastRoute);
  server.on("/api/countdown", HTTP_POST, [] { corsHeaders(); countdownRoute(server.hasArg("_token") ? false : true); });
  server.on("/api/countdown", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });
  server.on("/api/brightness", HTTP_POST, apiBrightnessRoute);
  server.on("/api/brightness", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });
  server.on("/api/sync", HTTP_POST, [] {
    corsHeaders();
    if (!server.hasArg("_token") && !integrationAuthorized()) return;
    if (server.hasArg("_token") && !authorized()) return;
    configTzTime(cfg.tz.c_str(), NTP_SERVER_1, NTP_SERVER_2);
    reply(200, "Time synchronization requested.");
  });
  server.on("/api/sync", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });

  server.on("/api/name", HTTP_POST, nameRoute);
  server.on("/api/name", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });

  // Peer direct API routes (authenticated via X-Clock-Key)
  server.on("/api/enroll", HTTP_POST, [] {
    corsHeaders();
    String body = "{\"mac\":" + quoteJson(clockMacStr) + ",\"hostname\":" + quoteJson(clockHostname) + ",\"name\":" + quoteJson(clockFriendlyName) + ",\"key\":" + quoteJson(apiKey) + "}";
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", body);
  });
  server.on("/api/animation", HTTP_POST, apiAnimationRoute);
  server.on("/api/animation", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });
  server.on("/api/animation/list", HTTP_GET, apiAnimationListRoute);
  server.on("/api/animation/list", HTTP_OPTIONS, [] { corsHeaders("GET, OPTIONS"); server.send(204); });
  server.on("/api/animation/slot", HTTP_GET, apiAnimationSlotRoute);
  server.on("/api/animation/slot", HTTP_OPTIONS, [] { corsHeaders("GET, OPTIONS"); server.send(204); });
  server.on("/api/animation/save", HTTP_POST, apiAnimationSaveRoute);
  server.on("/api/reminder", HTTP_POST, [] { corsHeaders(); reminderRoute(true); });
  server.on("/api/reminder", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });
  server.on("/api/settings", HTTP_POST, [] { corsHeaders(); displayRoute(true); });
  server.on("/api/settings", HTTP_OPTIONS, [] { corsHeaders(); server.send(204); });

  // Over-the-air firmware update route
  server.on("/api/update", HTTP_POST, []() {
    if (!authorized()) return;
    server.sendHeader("Connection", "close");
    server.send(200, "application/json", Update.hasError() ? "{\"status\":\"error\",\"message\":\"Update failed\"}" : "{\"status\":\"ok\",\"message\":\"Update successful! Rebooting...\"}");
    delay(500);
    ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      otaUploadAuthorized = server.hasArg("_token") && server.arg("_token") == csrfToken;
      if (!otaUploadAuthorized) return;
      Serial.printf("OTA Start: %s\n", upload.filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (!otaUploadAuthorized) return;
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (!otaUploadAuthorized) return;
      if (Update.end(true)) {
        Serial.printf("OTA Success: %u bytes\n", upload.totalSize);
      } else {
        Update.printError(Serial);
      }
    }
  });

  // Standard web routes
  server.on("/reminder", HTTP_POST, [] { reminderRoute(false); });
  server.on("/reminder-test", HTTP_POST, reminderTestRoute);
  server.on("/integration", HTTP_POST, [] {
    if (!authorized()) return;
    if (!apiKey.length()) {
      reply(503, "Integration key unavailable: persistent storage must work first.");
      return;
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"message\":\"Integration key ready.\",\"key\":" + quoteJson(apiKey) + "}");
  });
  server.on("/settings", HTTP_POST, [] { displayRoute(false); });
  server.on("/wifi", HTTP_POST, wifiRoute);
  server.on("/sync", HTTP_POST, [] {
    if (!authorized()) return;
    if (WiFi.status() != WL_CONNECTED) {
      reply(409, "Connect clock to Wi-Fi first.");
      return;
    }
    configTzTime(cfg.tz.c_str(), NTP_SERVER_1, NTP_SERVER_2);
    reply(200, "Time synchronization requested.");
  });
  server.on("/setup", HTTP_POST, [] {
    if (!authorized()) return;
    startAP();
    reply(apActive ? 200 : 503, apActive ? "Setup Wi-Fi opened for 1 minute." : "Could not start setup Wi-Fi.");
  });

  server.on("/api/printer", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", Printer::statusJson());
  });
  server.on("/api/printer", HTTP_POST, [] {
    if (!authorized()) return;
    uint8_t slot = uint8_t(constrain(server.hasArg("slot") ? server.arg("slot").toInt() : 0, 0, Printer::MAX_PRINTERS - 1));
    Printer::SlotConfig c = Printer::getSlotConfig(slot);
    if (server.hasArg("type")) c.type = uint8_t(constrain(server.arg("type").toInt(), 0, 5));
    if (server.hasArg("name")) { c.name = server.arg("name"); c.name.trim(); }
    if (server.hasArg("host")) { c.host = server.arg("host"); c.host.trim(); }
    if (server.hasArg("port")) {
      int p = server.arg("port").toInt();
      c.port = (p >= 1 && p <= 65535) ? uint16_t(p) : Printer::defaultPort(c.type);
    }
    if (server.hasArg("serial")) { c.serial = server.arg("serial"); c.serial.trim(); }
    if (server.hasArg("apiKey")) {
      String k = server.arg("apiKey");
      k.trim();
      if (k.length() || server.hasArg("clearKey")) c.apiKey = k;
    }
    Printer::saveSlotConfig(prefs, storageReady, slot, c);

    Printer::GlobalConfig g = Printer::getGlobalConfig();
    if (server.hasArg("pollSec")) g.pollSec = uint16_t(constrain(server.arg("pollSec").toInt(), 3, 120));
    g.notifyStart = server.hasArg("notifyStart");
    g.notifyDone = server.hasArg("notifyDone");
    g.autoSwitch = server.hasArg("autoSwitch");
    g.touchFlip = server.hasArg("touchFlip");
    Printer::saveGlobalConfig(prefs, storageReady, g);

    if (c.type != Printer::TYPE_OFF) Printer::pollSlot(slot);
    renderDisplay();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", Printer::statusJson());
  });
  server.on("/api/printer/test", HTTP_POST, [] {
    if (!authorized()) return;
    uint8_t slot = uint8_t(constrain(server.hasArg("slot") ? server.arg("slot").toInt() : 0, 0, Printer::MAX_PRINTERS - 1));
    Printer::pollSlot(slot);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", Printer::statusJson());
  });
  server.on("/api/printer/toggle", HTTP_POST, [] {
    if (!authorized()) return;
    Printer::toggleView();
    renderDisplay();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", Printer::statusJson());
  });

  server.on("/api/apps", HTTP_GET, [] {
    String s = "{\"apps\":" + AppEngine::listJson() + ",\"starters\":" + AppEngine::startersJson() + "}";
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", s);
  });
  server.on("/api/apps/detail", HTTP_GET, [] {
    String id = server.arg("id");
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", AppEngine::detailJson(id));
  });
  server.on("/api/apps/code", HTTP_GET, [] {
    String id = server.arg("id");
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain; charset=utf-8", AppEngine::getCode(id));
  });
  server.on("/api/apps/save", HTTP_POST, [] {
    if (!authorized()) return;
    String outId, outErr;
    bool ok = AppEngine::saveAppCode(server.arg("id"), server.arg("code"), outId, outErr);
    if (!ok) { reply(400, outErr.length() ? outErr : "Save failed"); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"ok\":true,\"id\":" + quoteJson(outId) + "}");
  });
  server.on("/api/apps/config", HTTP_POST, [] {
    if (!authorized()) return;
    String id = server.arg("id"), outErr;
    String kv;
    for (int i = 0; i < server.args(); ++i) {
      String k = server.argName(i);
      if (k == "_token" || k == "id") continue;
      String v = server.arg(i);
      v.replace("\n", " ");
      v.replace("\r", "");
      kv += k + "=" + v + "\n";
    }
    bool ok = AppEngine::saveAppConfig(id, kv, outErr);
    if (!ok) { reply(400, outErr.length() ? outErr : "Config error"); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", AppEngine::detailJson(id));
  });
  server.on("/api/apps/toggle", HTTP_POST, [] {
    if (!authorized()) return;
    String id = server.arg("id"), outErr;
    bool hasEn = server.hasArg("enabled"), en = server.arg("enabled") == "1" || server.arg("enabled") == "true";
    bool hasPin = server.hasArg("pinToTap"), pin = server.arg("pinToTap") == "1" || server.arg("pinToTap") == "true";
    bool ok = AppEngine::setAppFlags(id, hasEn, en, hasPin, pin, outErr);
    if (!ok) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", AppEngine::detailJson(id));
  });
  server.on("/api/apps/trigger", HTTP_POST, [] {
    if (!authorized()) return;
    String id = server.arg("id"), outErr;
    if (!AppEngine::triggerApp(id, outErr)) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", AppEngine::detailJson(id));
  });
  server.on("/api/apps/delete", HTTP_POST, [] {
    if (!authorized()) return;
    String id = server.arg("id"), outErr;
    if (!AppEngine::deleteApp(id, outErr)) { reply(400, outErr); return; }
    reply(200, "Deleted app: " + id);
  });
  server.on("/api/touch", HTTP_POST, [] {
    if (!authorized()) return;
    for (uint8_t i = 0; i < MAX_TOUCH_PADS; ++i) {
      String ps = "p" + String(i) + "_pin";
      String ss = "p" + String(i) + "_sens";
      String as = "p" + String(i) + "_act";
      bool pinChanged = false;
      if (server.hasArg(ps)) {
        int np = server.arg(ps).toInt();
        int8_t validated = (np >= 0 && isValidTouchPin(np)) ? int8_t(np) : -1;
        if (validated != touchPads[i].pin) {
          touchPads[i].pin = validated;
          pinChanged = true;
        }
      }
      if (server.hasArg(ss)) {
        touchPads[i].sensPct = uint8_t(constrain(server.arg(ss).toInt(), 1, 25));
      }
      if (server.hasArg(as)) {
        touchPads[i].action = uint8_t(constrain(server.arg(as).toInt(), 0, 5));
      }
      if (storageReady) {
        prefs.putChar(("tp" + String(i) + "p").c_str(), touchPads[i].pin);
        prefs.putUChar(("tp" + String(i) + "s").c_str(), touchPads[i].sensPct);
        prefs.putUChar(("tp" + String(i) + "a").c_str(), touchPads[i].action);
      }
      if (pinChanged) calibrateTouchPad(i);
    }
    reply(200, "Touch pad settings saved & calibrated.");
  });
  server.on("/api/touch/calibrate", HTTP_POST, [] {
    if (!authorized()) return;
    initTouch();
    reply(200, "Touch baselines recalibrated.");
  });
  server.on("/api/apps/starter", HTTP_POST, [] {
    if (!authorized()) return;
    String outId, outErr;
    if (!AppEngine::installStarter(server.arg("starter"), outId, outErr)) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"ok\":true,\"id\":" + quoteJson(outId) + "}");
  });

  // Tier-2 Packaged Plugin & GitHub Store routes
  server.on("/api/plugins", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"plugins\":" + AppEngine::pluginsJson() + ",\"apps\":" + AppEngine::listJson() + "}");
  });
  server.on("/api/plugins/state", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", AppEngine::detailJson(server.arg("id")));
  });
  server.on("/api/plugins/history", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", AppEngine::historyJson(server.arg("id"), server.arg("series")));
  });
  server.on("/api/plugins/msg", HTTP_POST, [] {
    if (!authorized()) return;
    String id = server.arg("id"), outErr;
    if (!AppEngine::sendPluginMessage(id, server.arg("payload"), outErr)) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", AppEngine::detailJson(id));
  });
  server.on("/api/catalog/fetch", HTTP_POST, [] {
    if (!authorized()) return;
    String body, outErr;
    if (!AppEngine::fetchRemoteUrl(server.arg("url"), body, outErr)) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", body);
  });
  server.on("/api/plugins/install", HTTP_POST, [] {
    if (!authorized()) return;
    String outId, outErr;
    if (!AppEngine::installFromUrl(server.arg("kind"), server.arg("url"), outId, outErr)) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"ok\":true,\"id\":" + quoteJson(outId) + "}");
  });
  server.on("/api/plugins/upload", HTTP_POST, [] {
    if (!authorized()) return;
    String outErr;
    bool fin = server.arg("finish") == "1" || server.arg("finish") == "true";
    if (!AppEngine::savePluginFile(server.arg("id"), server.arg("file"), server.arg("content"), fin, outErr)) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/plugins/delete", HTTP_POST, [] {
    if (!authorized()) return;
    String outErr;
    if (!AppEngine::deletePlugin(server.arg("id"), outErr)) { reply(400, outErr); return; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.onNotFound([] {
    String uri = server.uri();
    if (fsMounted && uri.startsWith("/plugin/")) {
      String rest = uri.substring(8);
      int sl = rest.indexOf('/');
      String pid = (sl >= 0) ? rest.substring(0, sl) : rest;
      String rel = (sl >= 0) ? rest.substring(sl + 1) : String("index.html");
      if (!rel.length()) rel = "index.html";
      bool safe = pid.length() > 0 && pid.indexOf("..") < 0 && rel.indexOf("..") < 0 && rel.indexOf('\\') < 0;
      if (safe) {
        String path = "/plugins/" + pid + "/" + rel;
        if (LittleFS.exists(path)) {
          String ct = "text/plain";
          if (rel.endsWith(".html") || rel.endsWith(".htm")) ct = "text/html; charset=utf-8";
          else if (rel.endsWith(".js")) ct = "application/javascript; charset=utf-8";
          else if (rel.endsWith(".css")) ct = "text/css; charset=utf-8";
          else if (rel.endsWith(".json")) ct = "application/json";
          else if (rel.endsWith(".svg")) ct = "image/svg+xml";
          else if (rel.endsWith(".png")) ct = "image/png";
          File f = LittleFS.open(path, "r");
          if (f) {
            server.sendHeader("Cache-Control", "no-store");
            server.streamFile(f, ct);
            f.close();
            return;
          }
        }
      }
    }
    if (apActive) {
      server.sendHeader("Location", "http://192.168.4.1/");
      server.send(302, "text/plain", "");
    } else server.send(404, "text/plain", "Not found");
  });

  const char* integrationHeaders[] = {"X-Clock-Key"};
  server.collectHeaders(integrationHeaders, 1);
  server.begin();
  disconnectAt = millis();
  retryAt = millis();
  startStation();
  renderDisplay();
}

void loop() {
  serviceUsbSetup();
  server.handleClient();
  if (apActive) dns.processNextRequest();
  serviceWiFi();
  updateTouch();

  static uint32_t lastDraw = 0;
  const uint32_t now = millis();
  Smoker::service(now, WiFi.status() == WL_CONNECTED && !apActive, cfg.h24);
  AppEngine::tick(now, WiFi.status() == WL_CONNECTED && !apActive);
  Printer::tick();
  {
    const Printer::GlobalConfig& pc = Printer::getGlobalConfig();
    const bool multi = Printer::enabledCount() > 1;
    for (uint8_t i = 0; i < Printer::MAX_PRINTERS; ++i) {
      const Printer::SlotStatus& ps = Printer::getSlotStatus(i);
      const Printer::SlotConfig& sc = Printer::getSlotConfig(i);
      String tag = (multi && sc.name.length()) ? (sc.name + " ") : String("PRINT ");
      if (ps.justStarted) {
        Printer::clearSlotEvents(i);
        if (pc.autoSwitch) Printer::setViewActive(true);
        if (pc.notifyStart && !sequencedMessage.isActive() && !reminderSequencer.isActive()) {
          executeLocalMessage("text", tag + "STARTED!", 40, 8, 1000);
        }
      } else if (ps.justFinished) {
        Printer::clearSlotEvents(i);
        if (pc.notifyDone && !sequencedMessage.isActive() && !reminderSequencer.isActive()) {
          executeLocalMessage("text", tag + "COMPLETE!", 40, 12, 1000);
        }
      } else if (ps.justErrored) {
        Printer::clearSlotEvents(i);
        if (!sequencedMessage.isActive() && !reminderSequencer.isActive()) {
          executeLocalMessage("text", tag + "ERROR!", 40, 10, 1000);
        }
      }
    }
  }
  uint32_t interval = (AppEngine::displayActive() || Smoker::displayActive()) ? 35U : (Printer::displayActive() ? 50U : 200U);
  if (sequencedMessage.isActive() || reminderSequencer.isActive()) {
    interval = 15U;
  } else if (animationPlayer.isActive()) {
    interval = 25U;
  }

  if (uint32_t(now - lastDraw) >= interval) {
    lastDraw = now;
    renderDisplay();
  }
  delay(2);
}
