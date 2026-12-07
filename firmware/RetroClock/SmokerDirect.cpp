#include "SmokerDirect.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <atomic>
#include <freertos/queue.h>

namespace SmokerDirect {
namespace {
enum class State { Idle, Connecting, Polling };
std::atomic<State> state{State::Idle};
std::atomic<bool> permitted{false};
std::atomic<uint32_t> lastReply{0}, retryAt{0}, replyCount{0}, attemptCount{0};
std::atomic<const char*> lastFailure{""};
QueueHandle_t peers = nullptr, readings = nullptr;

const char* pollBooster(NimBLEClient& client, const Peer& peer) {
  if (!permitted) return "";
  if (!client.connect(NimBLEAddress(peer.address, peer.addressType), true, false, false)) return "connect-failed";
  if (!permitted) return "";

  auto* service = client.getService("93bb7cab-eb14-c5a9-2354-a24f4df9330f");
  if (!service) return "service-missing";
  auto* notify = service->getCharacteristic("ff01");
  auto* command = service->getCharacteristic("ff02");
  if (!notify || !command || (!command->canWriteNoResponse() && !command->canWrite()))
    return "characteristics-missing";

  lastReply = millis();
  if (!notify->subscribe(notify->canNotify(),
      [peer](NimBLERemoteCharacteristic*, uint8_t* data, size_t length, bool) {
        if (!permitted) return;
        Sample sample;
        if (!bean_tempspike::decodeTp960Notification(data, length, sample.data)) return;
        sample.peer = peer;
        sample.at = millis();
        lastReply = sample.at;
        ++replyCount;
        xQueueOverwrite(readings, &sample);
      })) return "subscribe-failed";

  state = State::Polling;
  uint32_t lastPoll = millis() - 5000;
  while (permitted && client.isConnected()) {
    const uint32_t now = millis();
    if (static_cast<int32_t>(now - lastReply) > 20000) return "reply-timeout";
    if (now - lastPoll >= 5000) {
      const uint8_t request[] = {0x01, 0x00};
      if (!command->writeValue(request, sizeof(request), command->canWrite()))
        return "write-failed";
      lastPoll = now;
    }
    vTaskDelay(pdMS_TO_TICKS(25));
  }
  return permitted ? "disconnected" : "";
}

void work(void*) {
  Peer peer;
  while (xQueueReceive(peers, &peer, portMAX_DELAY) == pdTRUE) {
    // NimBLE service discovery and subscriptions are synchronous. Keep them
    // off the clock loop so touch, the display and the web server stay live.
    auto* client = NimBLEDevice::createClient();
    if (client) {
      client->setConnectTimeout(9000);
      client->setConnectRetries(0);
      lastFailure = pollBooster(*client, peer);
      NimBLEDevice::deleteClient(client);
    } else {
      lastFailure = "client-unavailable";
    }
    retryAt = millis() + 20000;
    state = State::Idle;
  }
  vTaskDelete(nullptr);
}
}

bool begin() {
  if (peers && readings) return true;
  peers = xQueueCreate(1, sizeof(Peer));
  readings = xQueueCreate(1, sizeof(Sample));
  if (peers && readings && xTaskCreate(work, "smoker-ble", 6144, nullptr, 1, nullptr) == pdPASS) return true;
  if (peers) vQueueDelete(peers);
  if (readings) vQueueDelete(readings);
  peers = readings = nullptr;
  return false;
}

void service(bool enabled) {
  permitted = enabled;
  if (!enabled && readings) xQueueReset(readings);
}

bool canConnect(uint32_t now) {
  const uint32_t deadline = retryAt;
  return peers && permitted && state == State::Idle &&
         (!deadline || static_cast<int32_t>(now - deadline) >= 0);
}

void connect(const Peer& peer, uint32_t now) {
  if (!canConnect(now)) return;
  state = State::Connecting;
  lastFailure = "";
  ++attemptCount;
  xQueueOverwrite(peers, &peer);
}

bool busy() { return state != State::Idle; }
bool takeSample(Sample& sample) { return readings && xQueueReceive(readings, &sample, 0) == pdTRUE; }
const char* stateName() {
  switch (state.load()) {
    case State::Connecting: return "connecting";
    case State::Polling: return "polling";
    default: return "scanning";
  }
}
uint32_t replies() { return replyCount; }
uint32_t attempts() { return attemptCount; }
const char* failure() { return lastFailure; }
}
