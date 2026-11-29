#include "SmokerFollow.h"

#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <freertos/queue.h>

namespace SmokerFollow {
namespace {
constexpr size_t maxHostSize = 70;
struct Request {
  char host[maxHostSize] = {};
  uint32_t generation = 0;
  bool use24Hour = false;
};
struct Result {
  char text[112] = {};
  uint32_t generation = 0;
  bool responded = false;
};

QueueHandle_t requests = nullptr, results = nullptr;
String currentHost;
uint32_t generation = 0, lastRequest = 0, lastResponse = 0;
char currentText[112] = {};

void fetch(const Request& request, Result& result) {
  const String host(request.host);
  IPAddress address;
  if (host.endsWith(".local")) {
    address = MDNS.queryHost(host.substring(0, host.length() - 6), 1000);
  } else if (!address.fromString(host)) {
    return;
  }
  const IPAddress local = WiFi.localIP(), mask = WiFi.subnetMask();
  const auto remote = static_cast<uint32_t>(address);
  const auto subnet = static_cast<uint32_t>(mask);
  if (!remote || address == local || !subnet ||
      (remote & subnet) != (static_cast<uint32_t>(local) & subnet)) return;

  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(1200);
  http.setTimeout(1200);
  const String url = "http://" + address.toString() + "/api/smoker/live?h24=" +
                     (request.use24Hour ? "1" : "0");
  if (!http.begin(client, url)) return;
  const int status = http.GET();
  if (status == 204) {
    result.responded = true;
  } else if (status == 200 && http.getSize() > 0 &&
             static_cast<size_t>(http.getSize()) < sizeof(result.text)) {
    const int length = http.getSize();
    const String text = http.getString();
    if (text.length() == static_cast<unsigned>(length) &&
        (text.startsWith("Ambient: ") || text == "TempSpike: Signal lost")) {
      for (unsigned i = 0; i < text.length(); ++i) {
        if (text[i] < ' ' || text[i] > '\x7f') return;
      }
      strlcpy(result.text, text.c_str(), sizeof(result.text));
      result.responded = true;
    }
  }
}

void work(void*) {
  Request request;
  while (xQueueReceive(requests, &request, portMAX_DELAY) == pdTRUE) {
    Result result;
    result.generation = request.generation;
    if (WiFi.status() == WL_CONNECTED) fetch(request, result);
    xQueueOverwrite(results, &result);
  }
  vTaskDelete(nullptr);
}

bool start() {
  requests = xQueueCreate(1, sizeof(Request));
  results = xQueueCreate(1, sizeof(Result));
  if (requests && results && xTaskCreate(work, "smoker-follow", 6144, nullptr, 1, nullptr) == pdPASS) return true;
  if (requests) vQueueDelete(requests);
  if (results) vQueueDelete(results);
  requests = results = nullptr;
  return false;
}
}

bool validHost(const String& host) {
  if (!host.length()) return true;
  if (host.length() >= maxHostSize) return false;
  IPAddress address;
  if (address.fromString(host)) return address.toString() == host;
  if (!host.endsWith(".local")) return false;
  const unsigned length = host.length() - 6;
  if (!length || length > 63 || host[0] == '-' || host[length - 1] == '-') return false;
  for (unsigned i = 0; i < length; ++i) {
    const char c = host[i];
    if (!(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9') && c != '-') return false;
  }
  return true;
}

void service(uint32_t now, const String& host, bool use24Hour) {
  if (currentHost != host) {
    currentHost = host;
    ++generation;
    lastRequest = now - 5000;
    currentText[0] = '\0';
  }
  if (!host.length()) return;
  if (!requests && now - lastRequest >= 5000 && !start()) {
    lastRequest = now;
    return;
  }
  if (!requests) return;

  Result result;
  if (xQueueReceive(results, &result, 0) == pdTRUE &&
      result.generation == generation && result.responded) {
    strlcpy(currentText, result.text, sizeof(currentText));
    lastResponse = now;
  }
  if (now - lastResponse > 15000) currentText[0] = '\0';
  if (now - lastRequest >= 5000) {
    Request request;
    strlcpy(request.host, host.c_str(), sizeof(request.host));
    request.generation = generation;
    request.use24Hour = use24Hour;
    xQueueOverwrite(requests, &request);
    lastRequest = now;
  }
}

const char* ticker() { return currentText; }
}
