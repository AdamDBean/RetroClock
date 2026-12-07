#ifdef CLOCK_SMOKER
#include "Smoker.h"

#include <Preferences.h>
#include <atomic>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "SmokerFollow.h"
#include "SmokerLan.h"
#include <esp_system.h>
#include <time.h>
#include "SmokerUi.h"
#include "SmokerDirect.h"
#include "SmokerHistory.h"
#include "AppEngine.h"
#include "TempSpikeCore.h"
#include "TextCore.h"

namespace Smoker {
namespace {
using namespace bean_tempspike;
constexpr uint32_t staleMs = 30000;
constexpr uint32_t exitMs = 120000;
constexpr uint32_t reconnectMs = 15 * 60000;
constexpr uint32_t passiveScanMs = 24000;
constexpr uint32_t activeScanMs = 6000;
constexpr uint32_t sampleMs = 60000;
constexpr uint32_t etaWindowMs = 20 * 60000;
constexpr size_t historyCapacity = 24 * 60;
constexpr int defaultTargetF = 203;
constexpr int64_t earliestSyncedTime = 1704067200;
constexpr int64_t startLookbackSeconds = 24 * 60 * 60;

enum class Scan { Idle, Listening, Stopping, Failed };
std::atomic<Scan> scan{Scan::Idle};
Preferences settings;
bool storage = false;
bool enabled = false;
bool radioReady = false;
bool testedThisBoot = false;
bool recovered = false;
bool failed = false;
int targetF = defaultTargetF;
String targetName = "target";
bool showTicker = true;
using SmokerElection::Role;
Role role = Role::Off;
uint64_t clockId = 0;
String followHost;
TextCore::Message ticker;
bool tickerWasFresh = false;
constexpr uint8_t degreeGlyph = 0x7f;
uint32_t scanStartedAt = 0;
uint32_t wifiSince = 0;
bool activeScan = false;

using Reading = SmokerDirect::Sample;
bool directWanted = false;
bool lastReadingDirect = false;
Reading candidate;
portMUX_TYPE inboxMux = portMUX_INITIALIZER_UNLOCKED;
bool hasPending = false;
bool trackingAddress = false;
uint8_t selectedAddress[6] = {};
Reading pending;
Reading live;
ActivityTracker activity(10000, 400, staleMs, exitMs);
TrendHistory<historyCapacity> history;
uint32_t sessionStartedAt = 0;
uint32_t lastCookPacketAt = 0;
uint8_t cookAddress[6] = {};
bool restoredCook = false;
int64_t firstReadingEpoch = 0;
int64_t manualStartEpoch = 0;
EtaEstimate eta;
bool filesystemReady = false;
bool savedCookPending = false;
bool historyDirty = false;
unsigned savedSlot = 0;
uint32_t lastSaveAttempt = 0;
SmokerHistory::Header savedHeader;

float fahrenheit(float c) { return c * 1.8f + 32; }

// Discovery reports can also arrive as separate callbacks. Remember the
// advertised name by address and use only fresh data from that same sender.
struct SeenBooster {
  uint8_t address[6] = {};
  bool known = false;
  uint32_t nameAt = 0;
};
SeenBooster seen[8];
std::atomic<uint32_t> reports{0}, names{0}, temperatures{0};

void receive(const NimBLEAdvertisedDevice* device) {
  ++reports;
  const auto& payload = device->getPayload();
  if (payload.empty() || device->getAdvLength() > payload.size()) return;
  const size_t advertisementLength = device->getAdvLength();
  AdvertisementFields fields;
  if (!fields.read(payload.data(), advertisementLength) ||
      !fields.read(payload.data() + advertisementLength, payload.size() - advertisementLength)) return;
  uint8_t address[6];
  const auto* native = device->getAddress().getVal();
  std::reverse_copy(native, native + sizeof(address), address);

  const uint32_t now = millis();
  SeenBooster* cached = nullptr;
  SeenBooster* oldest = &seen[0];
  for (auto& item : seen) {
    if (item.known && memcmp(item.address, address, sizeof(item.address)) == 0) {
      cached = &item;
      break;
    }
    if (!item.known || (oldest->known && now - item.nameAt > now - oldest->nameAt)) oldest = &item;
  }
  if (fields.tp96) {
    ++names;
    if (!cached) cached = oldest;
    cached->known = true;
    cached->nameAt = now;
    memcpy(cached->address, address, sizeof(cached->address));
  }

  DecodedPacket decoded;
  if (!cached || now - cached->nameAt > 60000 ||
      !decodeTp96ManufacturerData(fields.manufacturer, fields.manufacturerLength, decoded) ||
      decoded.probe != 1) return;
  ++temperatures;
  const uint32_t at = millis();
  portENTER_CRITICAL(&inboxMux);
  if (!trackingAddress || memcmp(address, selectedAddress, sizeof(selectedAddress)) == 0) {
    pending.data = decoded;
    memcpy(pending.peer.address, address, sizeof(pending.peer.address));
    pending.peer.addressType = device->getAddressType();
    pending.at = at;
    hasPending = true;
  }
  portEXIT_CRITICAL(&inboxMux);
}

class ScanCallbacks final : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* device) override {
    if (device) {
      std::string mfg = device->getManufacturerData();
      AppEngine::pushBleAdv(device->getAddress().toString().c_str(),
                            device->getName().c_str(),
                            int8_t(device->getRSSI()),
                            reinterpret_cast<const uint8_t*>(mfg.data()),
                            mfg.size());
    }
    if (scan == Scan::Listening) receive(device);
  }
};
ScanCallbacks scanCallbacks;

bool startScan(uint32_t now) {
  scanStartedAt = now;
  if (!radioReady) {
    // Both Bluetooth hosts share the ESP32-S3 controller. Keep Wi-Fi modem
    // sleep enabled and verify it before invoking the shared startup code.
    if (enabled && settings.putBool("trial", true) != 1) return false;
    WiFi.setSleep(true);
    wifi_ps_type_t mode = WIFI_PS_NONE;
    if (esp_wifi_get_ps(&mode) != ESP_OK || mode != WIFI_PS_MIN_MODEM ||
        !NimBLEDevice::init("") || !SmokerDirect::begin()) return false;
    radioReady = true;
    auto* scanner = NimBLEDevice::getScan();
    scanner->setScanCallbacks(&scanCallbacks, true);
    scanner->setMaxResults(0);
    scanner->setDuplicateFilter(false);
    scanner->setInterval(160);
    scanner->setWindow(120);
    scanner->setScanResponseTimeout(1200);
  }
  auto* scanner = NimBLEDevice::getScan();
  scanner->setActiveScan(activeScan);
  scan = Scan::Listening;
  return scanner->start(0, false, true);
}

void stopScan() {
  if (scan != Scan::Listening) return;
  scan = Scan::Stopping;
  scan = NimBLEDevice::getScan()->stop() ? Scan::Idle : Scan::Failed;
}

bool saveMode(Role newRole, bool show) {
  const uint8_t value = (static_cast<uint8_t>(newRole) << 1) | (show ? 1 : 0);
  if (settings.putUChar("smokerMode", value) != 1) return false;
  role = newRole;
  showTicker = show;
  ticker.stop();
  return true;
}

void releaseProbe() {
  portENTER_CRITICAL(&inboxMux);
  trackingAddress = false;
  hasPending = false;
  portEXIT_CRITICAL(&inboxMux);
}

bool takeReading(Reading& next) {
  portENTER_CRITICAL(&inboxMux);
  const bool available = hasPending;
  if (available) {
    next = pending;
    hasPending = false;
    if (!trackingAddress) {
      trackingAddress = true;
      memcpy(selectedAddress, next.peer.address, sizeof(selectedAddress));
    }
  }
  portEXIT_CRITICAL(&inboxMux);
  return available;
}

void updateEta(uint32_t now) {
  eta = history.estimate(now, (targetF - 32) / 1.8f, etaWindowMs, 5 * sampleMs,
                         live.data.meatC);
}

const char* status(uint32_t now) {
  if (failed) return "error";
  if (recovered) return "recovered";
  if (!enabled) return role == Role::Off ? "disabled" : "standby";
  if (activity.fresh(now)) return "active";
  if (activity.stale(now)) return "stale";
  return scan == Scan::Listening ? "listening" : "starting";
}

const char* etaStatus(uint32_t now) {
  if (!activity.fresh(now)) return "unavailable";
  switch (eta.status) {
    case EtaStatus::Ready: return "ready";
    case EtaStatus::Reached: return "reached";
    case EtaStatus::Holding: return "holding";
    default: return "learning";
  }
}

int64_t clockEpoch() {
  const int64_t epoch = time(nullptr);
  return epoch >= earliestSyncedTime ? epoch : 0;
}

void loadSavedCook(uint32_t now) {
  if (!savedCookPending) return;
  const int64_t epoch = clockEpoch();
  if (epoch < savedHeader.firstEpoch) return;
  // A stored start may be seconds apart from the millisecond sample clock.
  // Bound the reconstructed age to the millis() range without losing the graph.
  const uint64_t age = static_cast<uint64_t>(epoch - savedHeader.firstEpoch) * 1000;
  const uint32_t anchorAge = static_cast<uint32_t>(min<uint64_t>(
      UINT32_MAX, max<uint64_t>(age, savedHeader.lastOffsetMs)));
  const uint32_t anchor = now - anchorAge;
  savedCookPending = false;
  if (!SmokerHistory::load(savedSlot, savedHeader, anchor, history)) {
    history.clear();
    return;
  }
  sessionStartedAt = anchor;
  firstReadingEpoch = savedHeader.firstEpoch;
  manualStartEpoch = savedHeader.manualEpoch;
  memcpy(cookAddress, savedHeader.address, sizeof(cookAddress));
  restoredCook = !savedHeader.addressKnown;
  // Treat a very old saved graph as historical even across millis() rollover.
  lastCookPacketAt = age > UINT32_MAX ? now - reconnectMs - 1 : history.newest().atMs;
}

void saveCook(uint32_t now, bool immediate = false) {
  if (!filesystemReady || !historyDirty || !history.size() || savedCookPending) return;
  if (!firstReadingEpoch) {
    const int64_t epoch = clockEpoch();
    if (!epoch) return;
    firstReadingEpoch = epoch - (now - sessionStartedAt) / 1000;
  }
  if (!immediate && lastSaveAttempt && now - lastSaveAttempt < 5000) return;
  lastSaveAttempt = now;
  SmokerHistory::Header header;
  header.firstEpoch = firstReadingEpoch;
  header.manualEpoch = manualStartEpoch;
  header.lastOffsetMs = history.newest().atMs - sessionStartedAt;
  header.generation = savedHeader.generation + 1;
  header.count = history.size();
  memcpy(header.address, cookAddress, sizeof(cookAddress));
  header.addressKnown = !restoredCook;
  const unsigned nextSlot = savedSlot ^ 1U;
  if (SmokerHistory::save(nextSlot, header, sessionStartedAt, history)) {
    savedSlot = nextSlot;
    savedHeader = header;
    historyDirty = false;
  }
}

bool validTargetName(const String& name) {
  if (!name.length() || name.length() > 24) return false;
  for (unsigned i = 0; i < name.length(); ++i) {
    const char c = name[i];
    if (!(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') &&
        !(c >= '0' && c <= '9') && c != ' ' && c != '-') return false;
  }
  return true;
}

int64_t etaFinishEpoch(int64_t epoch) {
  return epoch && eta.status == EtaStatus::Ready ? epoch + lroundf(ceilf(eta.minutes) * 60) : 0;
}

void jsonNumber(char (&output)[16], float value, int decimals = 0) {
  if (isfinite(value)) snprintf(output, sizeof(output), "%.*f", decimals, value);
  else strcpy(output, "null");
}

// Restore an exported graph before restarting the receiver. Old samples
// remain historical and cannot make a live reading or trigger the ticker.
bool restoreSamples(const String& samples, uint32_t anchor, long spanSeconds, bool apply) {
  const char* cursor = samples.c_str();
  long previous = -60;
  size_t count = 0;
  while (*cursor) {
    char* end;
    const long seconds = strtol(cursor, &end, 10);
    if (end == cursor || *end != ',' || seconds < previous + 60 || seconds > spanSeconds) return false;
    cursor = end + 1;
    const long meat = strtol(cursor, &end, 10);
    if (end == cursor || *end != ',' || meat < -300 || meat > 5000) return false;
    cursor = end + 1;
    const long grill = strtol(cursor, &end, 10);
    if (end == cursor || (*end && *end != '\n') || grill < -300 || grill > 5000) return false;
    if (++count > historyCapacity) return false;
    if (apply) history.add(anchor + static_cast<uint32_t>(seconds) * 1000, meat / 10.0f,
                           grill / 10.0f, sampleMs);
    previous = seconds;
    cursor = *end ? end + 1 : end;
  }
  return count > 0;
}

void sendSnapshot(WebServer& server) {
  const uint32_t now = millis();
  const bool fresh = activity.fresh(now);
  char buffer[640];
  char meat[16], grill[16], minutes[16], battery[16], voltage[16], fit[16], early[16], late[16];
  const bool prediction = fresh && eta.status == EtaStatus::Ready;
  jsonNumber(meat, fresh ? fahrenheit(live.data.meatC) : NAN, 1);
  jsonNumber(grill, fresh ? fahrenheit(live.data.ambientC) : NAN, 1);
  jsonNumber(battery, fresh ? live.data.batteryPercent : NAN);
  jsonNumber(voltage, fresh ? live.data.batteryMillivolts : NAN);
  jsonNumber(minutes, fresh ? ceilf(eta.minutes) : NAN);
  jsonNumber(fit, prediction ? eta.fitQuality * 100.0f : NAN);
  jsonNumber(early, prediction ? floorf(eta.earlyMinutes) : NAN);
  jsonNumber(late, prediction ? ceilf(eta.lateMinutes) : NAN);

  const int64_t epoch = clockEpoch();
  if (epoch && history.size() && !firstReadingEpoch) {
    firstReadingEpoch = epoch - (now - sessionStartedAt) / 1000;
  }
  const int64_t cookStart = manualStartEpoch ? manualStartEpoch : firstReadingEpoch;
  const int64_t offset = firstReadingEpoch && manualStartEpoch ? firstReadingEpoch - manualStartEpoch : 0;
  snprintf(buffer, sizeof(buffer),
           "{\"status\":\"%s\",\"enabled\":%s,\"targetF\":%d,\"meatF\":%s,\"grillF\":%s,"
           "\"batteryPercent\":%s,\"batteryMillivolts\":%s,\"eta\":\"%s\",\"etaMinutes\":%s,"
           "\"etaFitPercent\":%s,\"etaEarlyMinutes\":%s,\"etaLateMinutes\":%s,"
           "\"targetName\":\"%s\",\"etaFinishEpoch\":%lld,\"savedHistoryPoints\":%lu,"
           "\"clockEpoch\":%lld,\"cookStartEpoch\":%lld,\"manualStart\":%s,\"cookElapsedOffset\":%lld,\"history\":[",
           status(now), enabled ? "true" : "false", targetF, meat, grill, battery, voltage,
           etaStatus(now), minutes, fit, early, late, targetName.c_str(),
           static_cast<long long>(prediction ? etaFinishEpoch(epoch) : 0),
           static_cast<unsigned long>(savedHeader.count), static_cast<long long>(epoch),
           static_cast<long long>(cookStart), manualStartEpoch ? "true" : "false", static_cast<long long>(offset));
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String chunk(buffer);
  chunk.reserve(1300);
  for (size_t i = 0; i < history.size(); ++i) {
    const auto& sample = history.oldest(i);
    snprintf(buffer, sizeof(buffer), "%s[%lu,%.1f,%.1f]", i ? "," : "",
             static_cast<unsigned long>((sample.atMs - sessionStartedAt) / 1000),
             fahrenheit(sample.meatTenthsC / 10.0f), fahrenheit(sample.ambientTenthsC / 10.0f));
    chunk += buffer;
    if (chunk.length() > 1150) {
      server.sendContent(chunk);
      chunk = "";
    }
  }
  snprintf(buffer, sizeof(buffer),
           "],\"role\":%u,\"showTicker\":%s,\"followHost\":\"%s\",\"following\":%s,\"receiver\":{\"reports\":%lu,\"tp96Names\":%lu,\"temperatureFrames\":%lu,"
           "\"connection\":\"%s\",\"source\":\"%s\",\"directAttempts\":%lu,\"directReplies\":%lu,\"directFailure\":\"%s\"}}",
           static_cast<unsigned>(role), showTicker ? "true" : "false", followHost.c_str(),
           SmokerFollow::ticker()[0] ? "true" : "false",
           static_cast<unsigned long>(reports.load()), static_cast<unsigned long>(names.load()),
           static_cast<unsigned long>(temperatures.load()), SmokerDirect::stateName(),
           !fresh ? "none" : lastReadingDirect ? "direct" : "broadcast",
           static_cast<unsigned long>(SmokerDirect::attempts()),
           static_cast<unsigned long>(SmokerDirect::replies()), SmokerDirect::failure());
  chunk += buffer;
  server.sendContent(chunk);
  server.sendContent("");
}
}

void begin(bool filesystemMounted, uint64_t deviceId) {
  clockId = deviceId;
  filesystemReady = filesystemMounted;
  if (filesystemReady) {
    for (unsigned slot = 0; slot < 2; ++slot) {
      SmokerHistory::Header header;
      if (SmokerHistory::validate<historyCapacity>(slot, header) &&
          (!savedCookPending || header.generation > savedHeader.generation)) {
        savedSlot = slot;
        savedHeader = header;
        savedCookPending = true;
      }
    }
  }
  storage = settings.begin("clock-smoker", false);
  if (!storage) return;
  const int savedTarget = settings.getInt("target", defaultTargetF);
  if (savedTarget >= 80 && savedTarget <= 212) targetF = savedTarget;
  const String targetSpec = settings.getString("targetSpec");
  const int separator = targetSpec.indexOf(':');
  if (separator > 0) {
    const int namedTarget = targetSpec.substring(0, separator).toInt();
    const String name = targetSpec.substring(separator + 1);
    if (namedTarget >= 80 && namedTarget <= 212 && validTargetName(name)) {
      targetF = namedTarget;
      targetName = name;
    }
  }
  const uint8_t mode = settings.getUChar("smokerMode", UINT8_MAX);
  if (mode <= 7) {
    role = static_cast<Role>(mode >> 1);
    showTicker = (mode & 1) != 0;
  } else {
    const String displaySpec = settings.getString("displaySpec", "1:");
    showTicker = displaySpec.startsWith("1:");
    if (settings.getBool("enabled", false)) role = Role::Preferred;
    else if (displaySpec.length() > 2) role = Role::Automatic;
    saveMode(role, showTicker);
  }
  const auto reset = esp_reset_reason();
  const bool crash = reset == ESP_RST_PANIC || reset == ESP_RST_INT_WDT ||
                     reset == ESP_RST_TASK_WDT || reset == ESP_RST_WDT;
  if (settings.getBool("trial", false) || (SmokerElection::priority(role) && crash)) {
    if (saveMode(Role::Display, showTicker)) settings.putBool("trial", false);
    role = Role::Display;
    recovered = true;
  }
}

void service(uint32_t now, bool wifiReady, bool use24Hour) {
  loadSavedCook(now);
  saveCook(now);
  const auto election = SmokerLan::service(now, wifiReady && role != Role::Off, clockId,
      failed || savedCookPending ? 0 : SmokerElection::priority(role));
  const String nextHost = election.source ? IPAddress(election.source).toString() : String();
  if (enabled != election.receive || nextHost != followHost) ticker.stop();
  if (enabled && !election.receive) {
    stopScan();
    releaseProbe();
    activity.reset();
    directWanted = false;
    activeScan = false;
    if (!testedThisBoot) settings.putBool("trial", false);
  }
  enabled = election.receive;
  followHost = nextHost;
  SmokerFollow::service(now, showTicker ? followHost : String(), use24Hour);
  SmokerDirect::service(enabled && !failed);
  now = millis();
  if (!wifiReady) wifiSince = now;
  if (!enabled || (directWanted && now - candidate.at > 40000)) directWanted = false;
  if (failed) return;
  // Retry the last directly polled booster during an active cook even if
  // its broadcasts have not reappeared yet.
  if (enabled && !directWanted && lastReadingDirect && activity.inUse() &&
      activity.ageMs(now) < exitMs && SmokerDirect::canConnect(now)) {
    candidate = live;
    candidate.at = now;
    directWanted = true;
  }
  const bool appBle = AppEngine::wantsBleScan();
  const bool prepareDirect = enabled && directWanted && testedThisBoot;
  if ((!enabled && !appBle) || prepareDirect || SmokerDirect::busy()) stopScan();
  if (!enabled && !appBle && scan == Scan::Idle && radioReady && !SmokerDirect::busy()) {
    NimBLEDevice::deinit(true);
    radioReady = false;
    WiFi.setSleep(false);
  }
  if (prepareDirect && scan == Scan::Idle) {
    SmokerDirect::connect(candidate.peer, now);
    directWanted = false;
  }
  if ((enabled || appBle) && !prepareDirect && !SmokerDirect::busy() && scan == Scan::Idle &&
      (radioReady || (wifiReady && now - wifiSince >= 5000))) {
    if (!startScan(now)) scan = Scan::Failed;
  }
  if (scan == Scan::Failed) {
    failed = true;
    enabled = false;
    if (radioReady) NimBLEDevice::getScan()->stop();
    if (saveMode(Role::Display, showTicker)) settings.putBool("trial", false);
    role = Role::Display;
    return;
  }
  if (!enabled) return;
  if (scan == Scan::Listening && !testedThisBoot && now - scanStartedAt >= 15000) {
    if (settings.putBool("trial", false) != 1) {
      scan = Scan::Failed;
      return;
    }
    testedThisBoot = true;
  }
  if (testedThisBoot && scan == Scan::Listening &&
      now - scanStartedAt >= (activeScan ? activeScanMs : passiveScanMs)) {
    stopScan();
    activeScan = !activeScan;
  }

  if (activity.update(now) ||
      (!activity.inUse() && activity.hasValidPacket() && activity.ageMs(now) > 10000)) {
    releaseProbe();
    activity.reset();
  }
  Reading next;
  const bool fromDirect = SmokerDirect::takeSample(next);
  if (!fromDirect && !takeReading(next)) return;
  // Once connected, a queued broadcast cannot replace the direct reading.
  if (!fromDirect && SmokerDirect::busy()) return;
  lastReadingDirect = fromDirect;
  live = next;
  // The callback can record a packet after the caller captured now.
  now = millis();
  if (!fromDirect && SmokerDirect::canConnect(now)) {
    candidate = next;
    directWanted = true;
  }
  if (activity.noteValidPacket(next.at)) {
    const bool reconnect = history.size() && next.at - lastCookPacketAt <= reconnectMs &&
                           (restoredCook || memcmp(next.peer.address, cookAddress, sizeof(cookAddress)) == 0);
    restoredCook = false;
    memcpy(cookAddress, next.peer.address, sizeof(cookAddress));
    if (!reconnect) {
      if (history.size()) manualStartEpoch = 0;
      history.clear();
      sessionStartedAt = next.at;
      firstReadingEpoch = clockEpoch();
    }
  }
  if (activity.inUse()) {
    lastCookPacketAt = next.at;
    if (history.add(next.at, next.data.meatC, next.data.ambientC, sampleMs)) historyDirty = true;
    updateEta(now);
  }
}

bool displayActive() {
  if (showTicker && (enabled ? activity.inUse() : SmokerFollow::ticker()[0])) return true;
  ticker.stop();
  return false;
}

void formatTicker(char (&sentence)[112], uint32_t now, bool use24Hour) {
  if (!activity.fresh(now)) {
    strcpy(sentence, "TempSpike: Signal lost");
  } else {
    char prediction[38];
    switch (eta.status) {
      case EtaStatus::Ready: {
        const int minutes = static_cast<int>(ceilf(eta.minutes));
        char duration[18];
        if (minutes >= 60) snprintf(duration, sizeof(duration), "%dh %02dm", minutes / 60, minutes % 60);
        else snprintf(duration, sizeof(duration), "%dm", minutes);
        char finish[14] = {};
        const time_t finishEpoch = etaFinishEpoch(clockEpoch());
        if (finishEpoch) {
          tm local = {};
          localtime_r(&finishEpoch, &local);
          if (use24Hour) snprintf(finish, sizeof(finish), " (%02d:%02d)", local.tm_hour, local.tm_min);
          else snprintf(finish, sizeof(finish), " (%d:%02d%s)", (local.tm_hour + 11) % 12 + 1,
                        local.tm_min, local.tm_hour < 12 ? "am" : "pm");
        }
        snprintf(prediction, sizeof(prediction), "%s%s", duration, finish);
        break;
      }
      case EtaStatus::Reached: strcpy(prediction, "reached"); break;
      case EtaStatus::Holding: strcpy(prediction, "holding"); break;
      default: strcpy(prediction, "learning"); break;
    }
    snprintf(sentence, sizeof(sentence), "Ambient: %ld%cF   Internal: %ld%cF   Time to %s %s",
             lroundf(fahrenheit(live.data.ambientC)), degreeGlyph, lroundf(fahrenheit(live.data.meatC)),
             degreeGlyph, targetName.c_str(), prediction);
  }
}

void renderTicker(uint32_t rows[8], uint32_t now, bool use24Hour,
                  uint8_t (*glyph)(uint8_t, uint8_t*)) {
  constexpr uint32_t stepMs = 45;
  constexpr uint32_t gap = 14;
  const bool fresh = enabled ? activity.fresh(now) : true;
  uint32_t column = (now - ticker.startedAt) / stepMs;
  const uint32_t previousPeriod = ticker.width + gap;
  if (!ticker.active || fresh != tickerWasFresh || column >= previousPeriod) {
    const uint32_t offset = ticker.active && fresh == tickerWasFresh ? column % previousPeriod : 0;
    tickerWasFresh = fresh;
    char sentence[112];
    if (enabled) formatTicker(sentence, now, use24Hour);
    else strlcpy(sentence, SmokerFollow::ticker(), sizeof(sentence));
    ticker.start(sentence, strlen(sentence), now - offset * stepMs, stepMs, 0, [glyph](uint8_t c, uint8_t* data) {
      if (c != degreeGlyph) return glyph(c, data);
      data[0] = 0x03;
      data[1] = 0x03;
      return static_cast<uint8_t>(2);
    });
    column = offset;
  }
  memset(rows, 0, sizeof(uint32_t) * 8);
  const uint32_t period = ticker.width + gap;
  for (uint32_t x = 0; x < 32; ++x) {
    const uint32_t source = (column + x) % period;
    if (source >= ticker.width) continue;
    for (unsigned y = 0; y < 8; ++y) {
      if (ticker.columns[source] & (1U << y)) rows[y] |= uint32_t(1) << x;
    }
  }
}

void addRoutes(WebServer& server, bool (*authorized)()) {
  server.on("/smoker", HTTP_GET, [&server] {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", SMOKER_UI);
  });
  server.on("/api/smoker", HTTP_GET, [&server] { sendSnapshot(server); });
  server.on("/api/smoker/live", HTTP_GET, [&server] {
    server.sendHeader("Cache-Control", "no-store");
    const uint32_t now = millis();
    if (!enabled || !activity.inUse()) {
      server.send(204);
      return;
    }
    char sentence[112];
    formatTicker(sentence, now, server.arg("h24") == "1");
    server.send(200, "application/octet-stream", sentence);
  });
  server.on("/api/smoker/history/restore", HTTP_POST, [&server, authorized] {
    if (!authorized()) return;
    if (enabled || history.size() || savedCookPending) {
      server.send(409, "text/plain", "Restore requires an empty graph and a disabled receiver.");
      return;
    }
    const int64_t now = clockEpoch();
    const String firstArg = server.arg("firstEpoch");
    const String startArg = server.arg("cookStartEpoch");
    const int64_t first = strtoll(firstArg.c_str(), nullptr, 10);
    const int64_t start = strtoll(startArg.c_str(), nullptr, 10);
    const String samples = server.arg("samples");
    constexpr int64_t week = 7 * 86400;
    if (!now || first < now - week || first > now || start < now - week || start > now ||
        firstArg != String(static_cast<unsigned long>(first)) ||
        startArg != String(static_cast<unsigned long>(start)) ||
        !restoreSamples(samples, 0, now - first, false)) {
      server.send(400, "text/plain", "The cook history is missing or invalid.");
      return;
    }
    sessionStartedAt = millis() - static_cast<uint32_t>(now - first) * 1000;
    firstReadingEpoch = first;
    manualStartEpoch = server.arg("manualStart") == "1" || first != start ? start : 0;
    restoreSamples(samples, sessionStartedAt, now - first, true);
    lastCookPacketAt = history.newest().atMs;
    restoredCook = true;
    historyDirty = true;
    saveCook(millis(), true);
    sendSnapshot(server);
  });
  server.on("/api/smoker/start", HTTP_POST, [&server, authorized] {
    if (!authorized()) return;
    const auto value = server.arg("epoch");
    if (value == "auto") {
      manualStartEpoch = 0;
      historyDirty = true;
      saveCook(millis(), true);
      sendSnapshot(server);
      return;
    }
    const int64_t now = clockEpoch();
    if (!now) {
      server.send(503, "text/plain", "Wait for the clock to sync its time.");
      return;
    }
    char* end = nullptr;
    const int64_t start = strtoll(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0' ||
        start < now - startLookbackSeconds || start > now) {
      server.send(400, "text/plain", "Choose a start within the last 24 hours.");
      return;
    }
    manualStartEpoch = start;
    historyDirty = true;
    saveCook(millis(), true);
    sendSnapshot(server);
  });
  server.on("/api/smoker", HTTP_POST, [&server, authorized] {
    if (!authorized()) return;
    if (!storage) {
      server.send(503, "text/plain", "Clock settings storage is unavailable.");
      return;
    }
    if (server.hasArg("role") && server.hasArg("showTicker")) {
      const String visibility = server.arg("showTicker");
      const String arg = server.arg("role");
      const int selection = arg.toInt();
      if ((visibility != "0" && visibility != "1") || selection < 0 || selection > 3 ||
          arg != String(selection)) {
        server.send(400, "text/plain", "Choose a Smoker role and display setting.");
        return;
      }
      const Role requested = static_cast<Role>(selection);
      if (SmokerElection::priority(requested) && failed) {
        server.send(409, "text/plain", "Restart the clock to retry Bluetooth.");
        return;
      }
      if (!saveMode(requested, visibility == "1")) {
        server.send(503, "text/plain", "Could not save the Smoker settings.");
        return;
      }
      recovered = false;
    } else if (server.hasArg("enabled") && !server.hasArg("targetF") && !server.hasArg("targetName")) {
      const auto value = server.arg("enabled");
      if (value != "0" && value != "1") {
        server.send(400, "text/plain", "Choose on or off.");
        return;
      }
      if (value == "1" && failed) {
        server.send(409, "text/plain", "Restart the clock to retry Bluetooth.");
        return;
      }
      if (!saveMode(value == "1" ? Role::Preferred : Role::Display, showTicker)) {
        server.send(503, "text/plain", "Could not save the receiver setting.");
        return;
      }
      recovered = false;
    } else if (server.hasArg("targetF") && !server.hasArg("enabled")) {
      const auto value = server.arg("targetF");
      const int target = value.toInt();
      if (value != String(target) || target < 80 || target > 212) {
        server.send(400, "text/plain", "Enter a whole temperature from 80 to 212 °F.");
        return;
      }
      String name = server.hasArg("targetName") ? server.arg("targetName") : targetName;
      name.trim();
      if (!name.length()) name = "target";
      if (!validTargetName(name)) {
        server.send(400, "text/plain", "Use up to 24 letters, numbers, spaces or hyphens for the target name.");
        return;
      }
      const String targetSpec = String(target) + ":" + name;
      if (settings.putString("targetSpec", targetSpec) != targetSpec.length()) {
        server.send(503, "text/plain", "Could not save the target.");
        return;
      }
      targetF = target;
      targetName = name;
      if (activity.fresh(millis())) updateEta(millis());
    } else {
      server.send(400, "text/plain", "Choose a receiver setting or a meat target.");
      return;
    }
    sendSnapshot(server);
  });
}
}
#endif
