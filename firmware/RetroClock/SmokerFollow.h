#pragma once
#include <Arduino.h>

namespace SmokerFollow {
bool validHost(const String& host);
void service(uint32_t now, const String& host, bool use24Hour);
const char* ticker();
}
