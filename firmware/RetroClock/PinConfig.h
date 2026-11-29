#pragma once
#include <stdint.h>

// Change GPIOs here when arranging wiring. These are GPIO labels, not header positions.
constexpr uint8_t DISPLAY_DIN = 4;
constexpr uint8_t DISPLAY_CS = 5;
constexpr uint8_t DISPLAY_CLK = 6;
constexpr uint8_t DISPLAY_MODULES = 4;
constexpr uint8_t TOUCH_PIN = 7; // Capacitive touch pad (GPIO7 on ESP32-S3; 255 = disabled)

constexpr char SETUP_PASSWORD[] = "clock-setup"; // WPA2 setup network; at least 8 characters.
constexpr char DEFAULT_TIMEZONE[] = "EST5EDT,M3.2.0,M11.1.0"; // US Eastern, automatic DST.
constexpr char NTP_SERVER_1[] = "pool.ntp.org";
constexpr char NTP_SERVER_2[] = "time.nist.gov";
static_assert(DISPLAY_DIN != DISPLAY_CLK && DISPLAY_DIN != DISPLAY_CS && DISPLAY_CLK != DISPLAY_CS,
              "Display pins must be different");
static_assert(DISPLAY_MODULES == 4, "This clock face is 32x8 / four modules");
