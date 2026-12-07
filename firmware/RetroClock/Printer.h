#pragma once
#include <Arduino.h>
#include <Preferences.h>

namespace Printer {

constexpr uint8_t MAX_PRINTERS = 4;

enum PrinterType : uint8_t {
  TYPE_OFF = 0,
  TYPE_MOONRAKER = 1,
  TYPE_OCTOPRINT = 2,
  TYPE_PRUSALINK = 3,
  TYPE_BAMBU_LAN = 4,
  TYPE_CREALITY_WS = 5
};

enum PrintState : uint8_t {
  STATE_OFFLINE = 0,
  STATE_IDLE = 1,
  STATE_PRINTING = 2,
  STATE_PAUSED = 3,
  STATE_COMPLETE = 4,
  STATE_ERROR = 5
};

struct SlotConfig {
  uint8_t type = TYPE_OFF;
  String name = "";
  String host = "";
  uint16_t port = 7125;
  String apiKey = "";      // API key (OctoPrint/PrusaLink) or Access Code (Bambu)
  String serial = "";      // Serial number (Bambu)
};

struct GlobalConfig {
  uint16_t pollSec = 10;
  bool notifyStart = true;
  bool notifyDone = true;
  bool autoSwitch = false;
  bool touchFlip = true;
};

struct SlotStatus {
  bool online = false;
  PrintState state = STATE_OFFLINE;
  int progress = 0;        // 0..100
  int remainingMin = -1;   // -1 = unknown
  String filename = "";
  String stateText = "OFFLINE";
  String lastError = "";
  uint32_t lastPollMs = 0;
  bool justStarted = false;
  bool justFinished = false;
  bool justErrored = false;
};

void begin(Preferences& prefs, bool storageReady);
void tick();
bool pollSlot(uint8_t slot);
bool isEnabled();
uint8_t enabledCount();
bool isViewActive();
void setViewActive(bool active);
void toggleView();
const SlotConfig& getSlotConfig(uint8_t slot);
const SlotStatus& getSlotStatus(uint8_t slot);
const GlobalConfig& getGlobalConfig();
bool saveSlotConfig(Preferences& prefs, bool storageReady, uint8_t slot, const SlotConfig& nextSlot);
bool saveGlobalConfig(Preferences& prefs, bool storageReady, const GlobalConfig& nextGlobal);
void clearSlotEvents(uint8_t slot);
bool displayActive();
void renderDisplay(uint32_t frame[8], uint32_t tick, uint8_t (*glyph)(uint8_t, uint8_t*));
String statusJson();
const char* typeName(uint8_t t);
uint16_t defaultPort(uint8_t t);

} // namespace Printer
