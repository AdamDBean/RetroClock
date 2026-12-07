#pragma once
#include <Arduino.h>
#include <stdint.h>

namespace AppEngine {

constexpr uint8_t MAX_APPS = 12;
constexpr uint8_t MAX_INPUTS = 10;

struct InputDef {
  String key;
  String type;      // text, number, bool, select, password, time
  String label;
  String defVal;
  String options;   // comma-separated for select
};

struct AppMeta {
  String id;
  String name;
  String desc;
  bool enabled = false;
  bool pinToTap = false;
  bool wantsDisplay = false;
  bool wantsBle = false;
  uint32_t everyMs = 0;
  uint32_t lastTickMs = 0;
  String statusText = "";
  String lastError = "";
  String logLines = "";
  String pubState = "";
  uint8_t inputCount = 0;
  InputDef inputs[MAX_INPUTS];
};

struct BleAdvPacket {
  char mac[18];
  char name[32];
  int8_t rssi;
  char mfgHex[65];
};

struct HostCallbacks {
  void (*scrollText)(const char* text, uint16_t speedMs, uint16_t durSec);
  void (*showText)(const char* text, uint16_t durSec);
  void (*playAnim)(uint8_t slot1to16);
  void (*setBrightness)(uint8_t level);
  uint8_t (*getBrightness)();
  bool (*getTime)(struct tm& localOut, bool& validOut);
  uint8_t (*glyph)(uint8_t c, uint8_t* outCols);
  void (*onDisplayRelease)();
};

void begin(bool fsMounted, const HostCallbacks& host);
void tick(uint32_t nowMs, bool wifiConnected);
bool handleTouchTap(int pin = -1);
bool wantsBleScan();
void pushBleAdv(const char* mac, const char* name, int8_t rssi, const uint8_t* mfg, size_t mfgLen);

bool displayActive();
void renderDisplay(uint32_t frame[8], uint32_t tick, uint8_t (*glyph)(uint8_t, uint8_t*));

// CRUD & Web API helpers
String listJson();
String detailJson(const String& id);
String getCode(const String& id);
bool saveAppCode(const String& requestedId, const String& code, String& outId, String& outErr);
bool saveAppConfig(const String& id, const String& pairsKv, String& outErr);
bool setAppFlags(const String& id, bool hasEnabled, bool enabled, bool hasPin, bool pinToTap, String& outErr);
bool triggerApp(const String& id, String& outErr);
bool deleteApp(const String& id, String& outErr);
bool installStarter(const String& starterKey, String& outId, String& outErr);
String startersJson();

// Tier-2 Packaged Plugin & GitHub Catalog helpers
bool sendPluginMessage(const String& id, const String& payload, String& outErr);
String historyJson(const String& id, const String& series);
String pluginsJson();
bool fetchRemoteUrl(const String& url, String& outBody, String& outErr);
bool savePluginFile(const String& id, const String& relPath, const String& content, bool finalizeLua, String& outErr);
bool installFromUrl(const String& kind, const String& url, String& outId, String& outErr);
bool deletePlugin(const String& id, String& outErr);

} // namespace AppEngine
