#pragma once

#ifdef CLOCK_SMOKER
#include <Arduino.h>
#include <WebServer.h>

namespace Smoker {
void begin(bool filesystemMounted, uint64_t deviceId);
void service(uint32_t now, bool wifiReady, bool use24Hour);
bool displayActive();
void renderTicker(uint32_t rows[8], uint32_t now, bool use24Hour,
                  uint8_t (*glyph)(uint8_t, uint8_t*));
void addRoutes(WebServer& server, bool (*authorized)());
}
#endif
