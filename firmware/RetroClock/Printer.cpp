#include "Printer.h"
#include "TextCore.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>

namespace Printer {

namespace {

SlotConfig g_slots[MAX_PRINTERS];
SlotStatus g_status[MAX_PRINTERS];
bool g_hasSeen[MAX_PRINTERS] = {};
uint32_t g_lastAttempt[MAX_PRINTERS] = {};
GlobalConfig g_global;
bool g_viewActive = false;
uint8_t g_nextHttpSlot = 0;
uint32_t g_lastHttpTickMs = 0;

// Persistent socket state for Bambu / Creality (per-slot)
WiFiClientSecure g_bambuTls[MAX_PRINTERS];
bool g_bambuConn[MAX_PRINTERS] = {};
uint32_t g_bambuPing[MAX_PRINTERS] = {};
uint32_t g_bambuPush[MAX_PRINTERS] = {};

WiFiClient g_crealityTcp[MAX_PRINTERS];
bool g_crealityConn[MAX_PRINTERS] = {};

bool extractJsonString(const String& body, const char* key, String& out) {
  String pat = String("\"") + key + "\"";
  int k = body.indexOf(pat);
  if (k < 0) return false;
  int colon = body.indexOf(':', k + pat.length());
  if (colon < 0) return false;
  int q1 = body.indexOf('"', colon + 1);
  if (q1 < 0) return false;
  int q2 = q1 + 1;
  while (q2 < (int)body.length()) {
    if (body[q2] == '"' && body[q2 - 1] != '\\') break;
    ++q2;
  }
  if (q2 >= (int)body.length()) return false;
  out = body.substring(q1 + 1, q2);
  return true;
}

bool extractJsonNumber(const String& body, const char* key, double& out) {
  String pat = String("\"") + key + "\"";
  int k = body.indexOf(pat);
  if (k < 0) return false;
  int colon = body.indexOf(':', k + pat.length());
  if (colon < 0) return false;
  int p = colon + 1;
  while (p < (int)body.length() && (body[p] == ' ' || body[p] == '\t' || body[p] == '\n' || body[p] == '\r')) ++p;
  if (p >= (int)body.length() || body[p] == 'n') return false;
  int end = p;
  while (end < (int)body.length() && (isDigit(body[end]) || body[end] == '.' || body[end] == '-' || body[end] == '+' || body[end] == 'e' || body[end] == 'E')) {
    ++end;
  }
  if (end == p) return false;
  out = body.substring(p, end).toDouble();
  return true;
}

String baseFileName(const String& raw) {
  int slash = raw.lastIndexOf('/');
  int bslash = raw.lastIndexOf('\\');
  int cut = max(slash, bslash);
  String f = (cut >= 0) ? raw.substring(cut + 1) : raw;
  f.trim();
  return f;
}

void applyParsedUpdate(uint8_t slot, PrintState nextState, int pct, int remMin, const String& fname, const String& rawState) {
  SlotStatus& st = g_status[slot];
  PrintState prev = st.state;
  st.online = true;
  st.state = nextState;
  st.progress = constrain(pct, 0, 100);
  st.remainingMin = remMin;
  if (fname.length()) st.filename = baseFileName(fname);
  st.stateText = rawState;
  st.lastError = "";
  st.lastPollMs = millis();

  if (g_hasSeen[slot]) {
    if (prev != STATE_PRINTING && nextState == STATE_PRINTING) {
      st.justStarted = true;
    } else if ((prev == STATE_PRINTING || prev == STATE_PAUSED) && nextState == STATE_COMPLETE) {
      st.justFinished = true;
    } else if (prev == STATE_PRINTING && nextState == STATE_ERROR) {
      st.justErrored = true;
    }
  }
  g_hasSeen[slot] = true;
}

void markOffline(uint8_t slot, const String& err) {
  SlotStatus& st = g_status[slot];
  st.online = false;
  st.state = STATE_OFFLINE;
  st.stateText = "OFFLINE";
  st.lastError = err;
}

String buildBaseUrl(const SlotConfig& cfg, uint16_t fallbackPort) {
  String h = cfg.host;
  h.trim();
  if (h.startsWith("http://")) h.remove(0, 7);
  else if (h.startsWith("https://")) h.remove(0, 8);
  int slash = h.indexOf('/');
  if (slash >= 0) h.remove(slash);
  uint16_t p = cfg.port ? cfg.port : fallbackPort;
  if (h.indexOf(':') < 0 && p != 80) {
    h += ":" + String(p);
  }
  return "http://" + h;
}

bool httpGetJson(const String& url, const char* apiHeaderName, const String& apiHeaderVal, String& outBody, int& outCode) {
  WiFiClient client;
  HTTPClient http;
  http.setTimeout(1500);
  http.setConnectTimeout(1200);
  if (!http.begin(client, url)) {
    outCode = -1;
    return false;
  }
  if (apiHeaderName && apiHeaderVal.length()) {
    http.addHeader(apiHeaderName, apiHeaderVal);
  }
  outCode = http.GET();
  if (outCode > 0 && outCode < 400) {
    outBody = http.getString();
    http.end();
    return true;
  }
  http.end();
  return false;
}

bool pollMoonraker(uint8_t slot) {
  const SlotConfig& cfg = g_slots[slot];
  String url = buildBaseUrl(cfg, 7125) + "/printer/objects/query?display_status&print_stats";
  String body;
  int code = 0;
  if (!httpGetJson(url, cfg.apiKey.length() ? "X-Api-Key" : nullptr, cfg.apiKey, body, code)) {
    markOffline(slot, code > 0 ? ("HTTP " + String(code)) : "Unreachable");
    return false;
  }
  String stateStr;
  if (!extractJsonString(body, "state", stateStr)) {
    markOffline(slot, "Invalid Moonraker JSON");
    return false;
  }
  stateStr.toLowerCase();
  double prog = 0.0, printDur = 0.0;
  extractJsonNumber(body, "progress", prog);
  extractJsonNumber(body, "print_duration", printDur);
  String fname;
  extractJsonString(body, "filename", fname);

  int pct = int(prog * 100.0 + 0.5);
  int remMin = -1;
  if (prog > 0.01 && printDur > 10.0) {
    double remSec = (printDur / prog) - printDur;
    if (remSec >= 0.0) remMin = int(remSec / 60.0 + 0.5);
  }

  PrintState st = STATE_IDLE;
  String label = "READY";
  if (stateStr == "printing") { st = STATE_PRINTING; label = "PRINTING"; }
  else if (stateStr == "paused") { st = STATE_PAUSED; label = "PAUSED"; }
  else if (stateStr == "complete") { st = STATE_COMPLETE; label = "COMPLETE"; pct = 100; remMin = 0; }
  else if (stateStr == "error") { st = STATE_ERROR; label = "ERROR"; }

  applyParsedUpdate(slot, st, pct, remMin, fname, label);
  return true;
}

bool pollOctoPrint(uint8_t slot) {
  const SlotConfig& cfg = g_slots[slot];
  String url = buildBaseUrl(cfg, 80) + "/api/job";
  String body;
  int code = 0;
  if (!httpGetJson(url, cfg.apiKey.length() ? "X-Api-Key" : nullptr, cfg.apiKey, body, code)) {
    markOffline(slot, code > 0 ? ("HTTP " + String(code)) : "Unreachable");
    return false;
  }
  String stateStr;
  if (!extractJsonString(body, "state", stateStr)) {
    markOffline(slot, "Invalid OctoPrint JSON");
    return false;
  }
  String low = stateStr;
  low.toLowerCase();
  double comp = 0.0, leftSec = -1.0;
  extractJsonNumber(body, "completion", comp);
  extractJsonNumber(body, "printTimeLeft", leftSec);
  String fname;
  extractJsonString(body, "name", fname);

  int pct = int(comp + 0.5);
  int remMin = (leftSec >= 0.0) ? int(leftSec / 60.0 + 0.5) : -1;

  PrintState st = STATE_IDLE;
  String label = "READY";
  if (low.indexOf("printing") >= 0) { st = STATE_PRINTING; label = "PRINTING"; }
  else if (low.indexOf("paused") >= 0 || low.indexOf("pausing") >= 0) { st = STATE_PAUSED; label = "PAUSED"; }
  else if (low.indexOf("error") >= 0 || low.indexOf("offline") >= 0) { st = STATE_ERROR; label = "ERROR"; }
  else if (pct >= 100) { st = STATE_COMPLETE; label = "COMPLETE"; }

  applyParsedUpdate(slot, st, pct, remMin, fname, label);
  return true;
}

bool pollPrusaLink(uint8_t slot) {
  const SlotConfig& cfg = g_slots[slot];
  String url = buildBaseUrl(cfg, 80) + "/api/v1/status";
  String body;
  int code = 0;
  if (!httpGetJson(url, cfg.apiKey.length() ? "X-Api-Key" : nullptr, cfg.apiKey, body, code)) {
    markOffline(slot, code > 0 ? ("HTTP " + String(code)) : "Unreachable");
    return false;
  }
  String stateStr;
  if (!extractJsonString(body, "state", stateStr)) {
    markOffline(slot, "Invalid PrusaLink JSON");
    return false;
  }
  String up = stateStr;
  up.toUpperCase();
  double prog = 0.0, leftSec = -1.0;
  extractJsonNumber(body, "progress", prog);
  extractJsonNumber(body, "time_remaining", leftSec);
  String fname;
  extractJsonString(body, "name", fname);

  int pct = int(prog + 0.5);
  int remMin = (leftSec >= 0.0) ? int(leftSec / 60.0 + 0.5) : -1;

  PrintState st = STATE_IDLE;
  String label = up;
  if (up == "PRINTING") st = STATE_PRINTING;
  else if (up == "PAUSED") st = STATE_PAUSED;
  else if (up == "FINISHED") { st = STATE_COMPLETE; pct = 100; remMin = 0; }
  else if (up == "ERROR" || up == "ATTENTION") st = STATE_ERROR;

  applyParsedUpdate(slot, st, pct, remMin, fname, label);
  return true;
}

void mqttWriteStr(uint8_t* buf, size_t& idx, const String& s) {
  uint16_t len = s.length();
  buf[idx++] = uint8_t(len >> 8);
  buf[idx++] = uint8_t(len & 0xFF);
  memcpy(buf + idx, s.c_str(), len);
  idx += len;
}

bool bambuSendConnect(uint8_t slot) {
  String cid = "retroclock-" + String(uint32_t(ESP.getEfuseMac()), HEX) + "-" + String(slot);
  String user = "bblp";
  String pass = g_slots[slot].apiKey;
  uint8_t pkt[256];
  size_t rem = 10 + 2 + cid.length() + 2 + user.length() + 2 + pass.length();
  if (rem + 4 > sizeof(pkt)) return false;

  size_t idx = 0;
  pkt[idx++] = 0x10;
  if (rem >= 128) {
    pkt[idx++] = uint8_t((rem % 128) | 0x80);
    pkt[idx++] = uint8_t(rem / 128);
  } else {
    pkt[idx++] = uint8_t(rem);
  }
  pkt[idx++] = 0x00; pkt[idx++] = 0x04;
  pkt[idx++] = 'M'; pkt[idx++] = 'Q'; pkt[idx++] = 'T'; pkt[idx++] = 'T';
  pkt[idx++] = 0x04;
  pkt[idx++] = 0xC2;
  pkt[idx++] = 0x00; pkt[idx++] = 0x3C;
  mqttWriteStr(pkt, idx, cid);
  mqttWriteStr(pkt, idx, user);
  mqttWriteStr(pkt, idx, pass);
  return g_bambuTls[slot].write(pkt, idx) == idx;
}

bool bambuSendSubscribe(uint8_t slot) {
  String topic = "device/" + g_slots[slot].serial + "/report";
  uint8_t pkt[160];
  size_t rem = 2 + 2 + topic.length() + 1;
  if (rem + 3 > sizeof(pkt)) return false;
  size_t idx = 0;
  pkt[idx++] = 0x82;
  pkt[idx++] = uint8_t(rem);
  pkt[idx++] = 0x00; pkt[idx++] = 0x01;
  mqttWriteStr(pkt, idx, topic);
  pkt[idx++] = 0x00;
  return g_bambuTls[slot].write(pkt, idx) == idx;
}

bool bambuSendPushAll(uint8_t slot) {
  String topic = "device/" + g_slots[slot].serial + "/request";
  String payload = "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\"}}";
  uint8_t pkt[256];
  size_t rem = 2 + topic.length() + payload.length();
  if (rem + 4 > sizeof(pkt)) return false;
  size_t idx = 0;
  pkt[idx++] = 0x30;
  if (rem >= 128) {
    pkt[idx++] = uint8_t((rem % 128) | 0x80);
    pkt[idx++] = uint8_t(rem / 128);
  } else {
    pkt[idx++] = uint8_t(rem);
  }
  mqttWriteStr(pkt, idx, topic);
  memcpy(pkt + idx, payload.c_str(), payload.length());
  idx += payload.length();
  return g_bambuTls[slot].write(pkt, idx) == idx;
}

void parseBambuChunk(uint8_t slot, const String& chunk) {
  String gcodeState, subtask;
  double pct = -1.0, remMin = -1.0;
  bool hasAny = extractJsonString(chunk, "gcode_state", gcodeState);
  if (extractJsonNumber(chunk, "mc_percent", pct)) hasAny = true;
  if (extractJsonNumber(chunk, "mc_remaining_time", remMin)) hasAny = true;
  extractJsonString(chunk, "subtask_name", subtask);
  if (!hasAny) return;

  PrintState st = g_status[slot].state;
  String label = g_status[slot].stateText;
  if (gcodeState.length()) {
    gcodeState.toUpperCase();
    label = gcodeState;
    if (gcodeState == "RUNNING" || gcodeState == "PREPARE") st = STATE_PRINTING;
    else if (gcodeState == "PAUSE") st = STATE_PAUSED;
    else if (gcodeState == "FINISH") st = STATE_COMPLETE;
    else if (gcodeState == "FAILED") st = STATE_ERROR;
    else st = STATE_IDLE;
  }
  int nextPct = (pct >= 0.0) ? int(pct + 0.5) : g_status[slot].progress;
  int nextRem = (remMin >= 0.0) ? int(remMin + 0.5) : g_status[slot].remainingMin;
  applyParsedUpdate(slot, st, nextPct, nextRem, subtask, label);
}

void serviceBambu(uint8_t slot) {
  const SlotConfig& cfg = g_slots[slot];
  if (!cfg.host.length() || !cfg.serial.length() || !cfg.apiKey.length()) {
    markOffline(slot, "Need IP, Serial & Access Code");
    return;
  }
  const uint32_t now = millis();
  WiFiClientSecure& tls = g_bambuTls[slot];
  if (!g_bambuConn[slot] || !tls.connected()) {
    g_bambuConn[slot] = false;
    if (g_lastAttempt[slot] && uint32_t(now - g_lastAttempt[slot]) < 5000U) return;
    g_lastAttempt[slot] = now;
    tls.stop();
    tls.setInsecure();
    tls.setTimeout(1500);
    uint16_t port = cfg.port ? cfg.port : 8883;
    if (!tls.connect(cfg.host.c_str(), port)) {
      markOffline(slot, "TLS connect failed");
      return;
    }
    if (!bambuSendConnect(slot)) {
      tls.stop();
      markOffline(slot, "MQTT connect failed");
      return;
    }
    uint32_t waitStart = millis();
    while (tls.available() < 4 && uint32_t(millis() - waitStart) < 1200U) delay(5);
    if (tls.available() >= 4) {
      uint8_t ack[4];
      tls.read(ack, 4);
      if (ack[0] == 0x20 && ack[3] == 0x00) {
        g_bambuConn[slot] = true;
        bambuSendSubscribe(slot);
        bambuSendPushAll(slot);
        g_bambuPing[slot] = now;
        g_bambuPush[slot] = now;
        if (!g_status[slot].online) {
          g_status[slot].online = true;
          g_status[slot].state = STATE_IDLE;
          g_status[slot].stateText = "CONNECTED";
          g_status[slot].lastError = "";
        }
      } else {
        tls.stop();
        markOffline(slot, "Bad Access Code");
        return;
      }
    } else {
      tls.stop();
      markOffline(slot, "MQTT timeout");
      return;
    }
  }

  if (tls.available()) {
    String window;
    window.reserve(640);
    uint32_t readStart = millis();
    int readCount = 0;
    while (tls.available() && readCount < 4096 && uint32_t(millis() - readStart) < 40U) {
      char c = char(tls.read());
      ++readCount;
      if (c >= 32 && c <= 126) {
        window += c;
        if (window.length() >= 600) {
          parseBambuChunk(slot, window);
          window = window.substring(300);
        }
      }
    }
    if (window.length()) parseBambuChunk(slot, window);
  }

  if (uint32_t(now - g_bambuPing[slot]) >= 25000U) {
    g_bambuPing[slot] = now;
    uint8_t ping[2] = {0xC0, 0x00};
    tls.write(ping, 2);
  }
  if (uint32_t(now - g_bambuPush[slot]) >= uint32_t(max<uint16_t>(10, g_global.pollSec)) * 1000U) {
    g_bambuPush[slot] = now;
    bambuSendPushAll(slot);
  }
}

void serviceCrealityWs(uint8_t slot) {
  const SlotConfig& cfg = g_slots[slot];
  if (!cfg.host.length()) {
    markOffline(slot, "Host missing");
    return;
  }
  const uint32_t now = millis();
  WiFiClient& tcp = g_crealityTcp[slot];
  if (!g_crealityConn[slot] || !tcp.connected()) {
    g_crealityConn[slot] = false;
    if (g_lastAttempt[slot] && uint32_t(now - g_lastAttempt[slot]) < 5000U) return;
    g_lastAttempt[slot] = now;
    tcp.stop();
    tcp.setTimeout(1200);
    uint16_t port = cfg.port ? cfg.port : 9999;
    if (!tcp.connect(cfg.host.c_str(), port)) {
      markOffline(slot, "WS connect failed");
      return;
    }
    String req = "GET / HTTP/1.1\r\nHost: " + cfg.host + ":" + String(port) +
                 "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n";
    tcp.print(req);
    uint32_t w = millis();
    String hdr;
    while (uint32_t(millis() - w) < 1000U) {
      while (tcp.available()) {
        char c = char(tcp.read());
        hdr += c;
        if (hdr.endsWith("\r\n\r\n")) break;
      }
      if (hdr.endsWith("\r\n\r\n")) break;
      delay(5);
    }
    if (hdr.indexOf("101") >= 0) {
      g_crealityConn[slot] = true;
      g_status[slot].online = true;
      g_status[slot].state = STATE_IDLE;
      g_status[slot].stateText = "CONNECTED";
      g_status[slot].lastError = "";
    } else {
      tcp.stop();
      markOffline(slot, "WS handshake failed");
      return;
    }
  }

  if (tcp.available()) {
    String chunk;
    chunk.reserve(512);
    uint32_t rStart = millis();
    while (tcp.available() && chunk.length() < 1024 && uint32_t(millis() - rStart) < 30U) {
      char c = char(tcp.read());
      if (c >= 32 && c <= 126) chunk += c;
    }
    double prog = -1.0, leftSec = -1.0, stNum = -1.0;
    String fname;
    bool has = extractJsonNumber(chunk, "printProgress", prog);
    if (extractJsonNumber(chunk, "printLeftTime", leftSec)) has = true;
    if (extractJsonNumber(chunk, "state", stNum)) has = true;
    extractJsonString(chunk, "printFileName", fname);
    if (has) {
      PrintState st = g_status[slot].state;
      String label = g_status[slot].stateText;
      if (stNum == 1) { st = STATE_PRINTING; label = "PRINTING"; }
      else if (stNum == 5) { st = STATE_PAUSED; label = "PAUSED"; }
      else if (stNum == 2) { st = STATE_COMPLETE; label = "COMPLETE"; }
      else if (stNum == 3 || stNum == 4) { st = STATE_ERROR; label = "ERROR"; }
      else if (stNum == 0) { st = STATE_IDLE; label = "IDLE"; }
      int pct = (prog >= 0.0) ? int(prog + 0.5) : g_status[slot].progress;
      int rem = (leftSec >= 0.0) ? int(leftSec / 60.0 + 0.5) : g_status[slot].remainingMin;
      applyParsedUpdate(slot, st, pct, rem, fname, label);
    }
  }
}

String slotKey(uint8_t slot, const char* suffix) {
  return "p" + String(slot) + "_" + suffix;
}

} // namespace

uint16_t defaultPort(uint8_t t) {
  switch (t) {
    case TYPE_MOONRAKER: return 7125;
    case TYPE_OCTOPRINT: return 80;
    case TYPE_PRUSALINK: return 80;
    case TYPE_BAMBU_LAN: return 8883;
    case TYPE_CREALITY_WS: return 9999;
    default: return 7125;
  }
}

const char* typeName(uint8_t t) {
  switch (t) {
    case TYPE_MOONRAKER: return "Klipper / Moonraker";
    case TYPE_OCTOPRINT: return "OctoPrint";
    case TYPE_PRUSALINK: return "PrusaLink";
    case TYPE_BAMBU_LAN: return "Bambu Lab (LAN MQTT)";
    case TYPE_CREALITY_WS: return "Creality OS (WS)";
    default: return "Off";
  }
}

void begin(Preferences& prefs, bool storageReady) {
  if (storageReady) {
    g_global.pollSec = constrain(prefs.getUShort("pr_poll", 10), 3, 120);
    g_global.notifyStart = prefs.getBool("pr_nstart", true);
    g_global.notifyDone = prefs.getBool("pr_ndone", true);
    g_global.autoSwitch = prefs.getBool("pr_auto", false);
    g_global.touchFlip = prefs.getBool("pr_tflip", true);

    for (uint8_t i = 0; i < MAX_PRINTERS; ++i) {
      g_slots[i].type = prefs.getUChar(slotKey(i, "type").c_str(), TYPE_OFF);
      g_slots[i].name = prefs.getString(slotKey(i, "name").c_str(), "Printer " + String(i + 1));
      g_slots[i].host = prefs.getString(slotKey(i, "host").c_str(), "");
      g_slots[i].port = prefs.getUShort(slotKey(i, "port").c_str(), defaultPort(g_slots[i].type));
      g_slots[i].apiKey = prefs.getString(slotKey(i, "key").c_str(), "");
      g_slots[i].serial = prefs.getString(slotKey(i, "ser").c_str(), "");
      if (g_slots[i].type > TYPE_CREALITY_WS) g_slots[i].type = TYPE_OFF;
    }

    // Migrate legacy single-printer keys into slot 0 if p0_type not set
    if (!prefs.isKey("p0_type") && prefs.isKey("pr_type")) {
      g_slots[0].type = prefs.getUChar("pr_type", TYPE_OFF);
      g_slots[0].host = prefs.getString("pr_host", "");
      g_slots[0].port = prefs.getUShort("pr_port", defaultPort(g_slots[0].type));
      g_slots[0].apiKey = prefs.getString("pr_key", "");
      g_slots[0].serial = prefs.getString("pr_ser", "");
      g_slots[0].name = "Printer 1";
    }
  }
  g_viewActive = false;
}

bool saveSlotConfig(Preferences& prefs, bool storageReady, uint8_t slot, const SlotConfig& nextSlot) {
  if (slot >= MAX_PRINTERS) return false;
  g_slots[slot] = nextSlot;
  if (g_slots[slot].type > TYPE_CREALITY_WS) g_slots[slot].type = TYPE_OFF;
  if (!g_slots[slot].port) g_slots[slot].port = defaultPort(g_slots[slot].type);
  if (!g_slots[slot].name.length()) g_slots[slot].name = "Printer " + String(slot + 1);

  g_bambuTls[slot].stop();
  g_bambuConn[slot] = false;
  g_crealityTcp[slot].stop();
  g_crealityConn[slot] = false;
  g_hasSeen[slot] = false;
  g_lastAttempt[slot] = 0;

  if (g_slots[slot].type == TYPE_OFF) {
    markOffline(slot, "Disabled");
    if (!isEnabled()) g_viewActive = false;
  } else {
    g_status[slot].lastError = "";
  }

  if (storageReady) {
    prefs.putUChar(slotKey(slot, "type").c_str(), g_slots[slot].type);
    prefs.putString(slotKey(slot, "name").c_str(), g_slots[slot].name);
    prefs.putString(slotKey(slot, "host").c_str(), g_slots[slot].host);
    prefs.putUShort(slotKey(slot, "port").c_str(), g_slots[slot].port);
    prefs.putString(slotKey(slot, "key").c_str(), g_slots[slot].apiKey);
    prefs.putString(slotKey(slot, "ser").c_str(), g_slots[slot].serial);
  }
  return true;
}

bool saveGlobalConfig(Preferences& prefs, bool storageReady, const GlobalConfig& nextGlobal) {
  g_global = nextGlobal;
  g_global.pollSec = constrain(g_global.pollSec, 3, 120);
  if (storageReady) {
    prefs.putUShort("pr_poll", g_global.pollSec);
    prefs.putBool("pr_nstart", g_global.notifyStart);
    prefs.putBool("pr_ndone", g_global.notifyDone);
    prefs.putBool("pr_auto", g_global.autoSwitch);
    prefs.putBool("pr_tflip", g_global.touchFlip);
  }
  return true;
}

bool pollSlot(uint8_t slot) {
  if (slot >= MAX_PRINTERS || g_slots[slot].type == TYPE_OFF) return false;
  if (WiFi.status() != WL_CONNECTED) {
    markOffline(slot, "Wi-Fi disconnected");
    return false;
  }
  if (!g_slots[slot].host.length()) {
    markOffline(slot, "Enter printer IP/host");
    return false;
  }
  g_lastAttempt[slot] = millis();
  switch (g_slots[slot].type) {
    case TYPE_MOONRAKER: return pollMoonraker(slot);
    case TYPE_OCTOPRINT: return pollOctoPrint(slot);
    case TYPE_PRUSALINK: return pollPrusaLink(slot);
    case TYPE_BAMBU_LAN: serviceBambu(slot); return g_status[slot].online;
    case TYPE_CREALITY_WS: serviceCrealityWs(slot); return g_status[slot].online;
    default: return false;
  }
}

void tick() {
  if (WiFi.status() != WL_CONNECTED) return;
  const uint32_t now = millis();

  // Persistent socket protocols (Bambu / Creality)
  for (uint8_t i = 0; i < MAX_PRINTERS; ++i) {
    if (g_slots[i].type == TYPE_BAMBU_LAN) serviceBambu(i);
    else if (g_slots[i].type == TYPE_CREALITY_WS) serviceCrealityWs(i);
  }

  // Stagger HTTP polling (at most 1 slot per ~1.5s, respecting per-slot pollSec)
  if (uint32_t(now - g_lastHttpTickMs) < 1500U) return;
  const uint32_t intervalMs = uint32_t(g_global.pollSec) * 1000U;
  for (uint8_t step = 0; step < MAX_PRINTERS; ++step) {
    uint8_t idx = (g_nextHttpSlot + step) % MAX_PRINTERS;
    uint8_t t = g_slots[idx].type;
    if (t == TYPE_MOONRAKER || t == TYPE_OCTOPRINT || t == TYPE_PRUSALINK) {
      if (g_lastAttempt[idx] == 0 || uint32_t(now - g_lastAttempt[idx]) >= intervalMs) {
        g_nextHttpSlot = (idx + 1) % MAX_PRINTERS;
        g_lastHttpTickMs = now;
        pollSlot(idx);
        break;
      }
    }
  }
}

uint8_t enabledCount() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < MAX_PRINTERS; ++i) {
    if (g_slots[i].type != TYPE_OFF) ++n;
  }
  return n;
}

bool isEnabled() { return enabledCount() > 0; }
bool isViewActive() { return isEnabled() && g_viewActive; }
void setViewActive(bool active) { g_viewActive = isEnabled() && active; }
void toggleView() { if (isEnabled()) g_viewActive = !g_viewActive; }
const SlotConfig& getSlotConfig(uint8_t slot) { return g_slots[slot < MAX_PRINTERS ? slot : 0]; }
const SlotStatus& getSlotStatus(uint8_t slot) { return g_status[slot < MAX_PRINTERS ? slot : 0]; }
const GlobalConfig& getGlobalConfig() { return g_global; }
void clearSlotEvents(uint8_t slot) {
  if (slot >= MAX_PRINTERS) return;
  g_status[slot].justStarted = false;
  g_status[slot].justFinished = false;
  g_status[slot].justErrored = false;
}

bool displayActive() { return isViewActive(); }

void renderDisplay(uint32_t frame[8], uint32_t tick, uint8_t (*glyph)(uint8_t, uint8_t*)) {
  // Collect active slots (preferring printing/paused slots if any are active, otherwise all enabled)
  uint8_t activeList[MAX_PRINTERS];
  uint8_t activeCount = 0;
  for (uint8_t i = 0; i < MAX_PRINTERS; ++i) {
    if (g_slots[i].type != TYPE_OFF && (g_status[i].state == STATE_PRINTING || g_status[i].state == STATE_PAUSED)) {
      activeList[activeCount++] = i;
    }
  }
  if (activeCount == 0) {
    for (uint8_t i = 0; i < MAX_PRINTERS; ++i) {
      if (g_slots[i].type != TYPE_OFF) activeList[activeCount++] = i;
    }
  }

  String txt = "PRNT OFF";
  if (activeCount > 0) {
    uint8_t pick = activeList[(tick / 4000U) % activeCount];
    const SlotConfig& cfg = g_slots[pick];
    const SlotStatus& st = g_status[pick];
    bool showName = enabledCount() > 1;
    String prefix = "";
    if (showName) {
      prefix = cfg.name;
      prefix.trim();
      prefix.toUpperCase();
      if (prefix.length() > 6) prefix = prefix.substring(0, 6);
      prefix += " ";
    }
    if (!st.online) {
      txt = prefix + "OFF";
    } else if (st.state == STATE_PRINTING) {
      txt = prefix + String(st.progress) + "%";
      if (st.remainingMin >= 0) {
        if (st.remainingMin >= 60) txt += " " + String(st.remainingMin / 60) + "H" + String(st.remainingMin % 60);
        else txt += " " + String(st.remainingMin) + "M";
      }
    } else if (st.state == STATE_PAUSED) {
      txt = prefix + "PAUSE " + String(st.progress) + "%";
    } else if (st.state == STATE_COMPLETE) {
      txt = prefix + "DONE!";
    } else if (st.state == STATE_ERROR) {
      txt = prefix + "ERR!";
    } else {
      txt = prefix + "IDLE";
    }
  }

  static TextCore::Message dispMsg;
  static String lastTxt;
  if (txt != lastTxt || !dispMsg.active) {
    lastTxt = txt;
    dispMsg.start(txt.c_str(), txt.length(), tick, 45, 0, glyph);
  }
  dispMsg.frame(frame, tick);
}

static String escJson(const String& in) {
  String out = "\"";
  for (size_t i = 0; i < in.length(); ++i) {
    char c = in[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c >= 32 && c <= 126) out += c;
  }
  out += "\"";
  return out;
}

String statusJson() {
  String s = "{";
  s += "\"enabled\":" + String(isEnabled() ? "true" : "false");
  s += ",\"enabledCount\":" + String(enabledCount());
  s += ",\"pollSec\":" + String(g_global.pollSec);
  s += ",\"notifyStart\":" + String(g_global.notifyStart ? "true" : "false");
  s += ",\"notifyDone\":" + String(g_global.notifyDone ? "true" : "false");
  s += ",\"autoSwitch\":" + String(g_global.autoSwitch ? "true" : "false");
  s += ",\"touchFlip\":" + String(g_global.touchFlip ? "true" : "false");
  s += ",\"viewActive\":" + String(g_viewActive ? "true" : "false");
  s += ",\"slots\":[";
  for (uint8_t i = 0; i < MAX_PRINTERS; ++i) {
    if (i > 0) s += ",";
    const SlotConfig& c = g_slots[i];
    const SlotStatus& st = g_status[i];
    s += "{";
    s += "\"slot\":" + String(i);
    s += ",\"enabled\":" + String(c.type != TYPE_OFF ? "true" : "false");
    s += ",\"type\":" + String(c.type);
    s += ",\"typeName\":" + escJson(typeName(c.type));
    s += ",\"name\":" + escJson(c.name);
    s += ",\"host\":" + escJson(c.host);
    s += ",\"port\":" + String(c.port);
    s += ",\"serial\":" + escJson(c.serial);
    s += ",\"hasKey\":" + String(c.apiKey.length() ? "true" : "false");
    s += ",\"online\":" + String(st.online ? "true" : "false");
    s += ",\"state\":" + escJson(st.stateText);
    s += ",\"progress\":" + String(st.progress);
    s += ",\"remainingMin\":" + String(st.remainingMin);
    s += ",\"filename\":" + escJson(st.filename);
    s += ",\"lastError\":" + escJson(st.lastError);
    s += "}";
  }
  s += "]}";
  return s;
}

} // namespace Printer
