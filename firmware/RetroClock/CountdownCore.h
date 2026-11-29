#pragma once
#include <Arduino.h>
#include <ctime>

namespace CountdownCore {

struct Config {
  bool enabled = true;
  String name = "HALLOWEEN";
  uint8_t month = 10;
  uint8_t day = 31;
  uint16_t year = 0; // 0 = recurring annual event
  String excitedMessage = "HAPPY HALLOWEEN!!";
  bool includeInReminder = true;
  uint8_t reminderMode = 0; // 0 = Append, 1 = Replace
};

// Calculate calendar days remaining until target date
inline int getDaysRemaining(const Config& cfg, const tm& local) {
  uint8_t targetM = (cfg.month >= 1 && cfg.month <= 12) ? cfg.month : 10;
  uint8_t targetD = (cfg.day >= 1 && cfg.day <= 31) ? cfg.day : 31;

  if ((local.tm_mon + 1) == targetM && local.tm_mday == targetD) {
    return 0; // Event Day!
  }

  int curYear = local.tm_year + 1900;
  int targetYear = (cfg.year > 0) ? cfg.year : curYear;

  std::tm targetTm = {};
  targetTm.tm_year = targetYear - 1900;
  targetTm.tm_mon = targetM - 1;
  targetTm.tm_mday = targetD;
  targetTm.tm_hour = 12; // Noon to avoid DST transitions
  targetTm.tm_min = 0;
  targetTm.tm_sec = 0;
  targetTm.tm_isdst = -1;

  std::tm todayTm = {};
  todayTm.tm_year = local.tm_year;
  todayTm.tm_mon = local.tm_mon;
  todayTm.tm_mday = local.tm_mday;
  todayTm.tm_hour = 12;
  todayTm.tm_min = 0;
  todayTm.tm_sec = 0;
  todayTm.tm_isdst = -1;

  time_t targetTime = mktime(&targetTm);
  time_t todayTime = mktime(&todayTm);

  // If recurring annual and target date already passed this calendar year:
  if (cfg.year == 0 && targetTime < todayTime) {
    targetTm.tm_year = curYear + 1 - 1900;
    targetTm.tm_hour = 12;
    targetTm.tm_isdst = -1;
    targetTime = mktime(&targetTm);
  }

  double diffSecs = difftime(targetTime, todayTime);
  int days = (int)(diffSecs / 86400.0 + 0.5);
  return days;
}

inline String sanitizeAscii(const String& in) {
  String out = "";
  out.reserve(in.length());
  for (size_t i = 0; i < in.length(); ++i) {
    char c = in[i];
    if (c >= 32 && c <= 126) {
      out += c;
    } else if (c == '\t' || c == '\n') {
      out += ' ';
    }
  }
  return out;
}

inline String formatCountdownMessage(const Config& cfg, int days) {
  String name = cfg.name;
  name.trim();
  if (name.length() == 0) name = "EVENT";

  if (days == 0) {
    String excited = cfg.excitedMessage;
    excited.trim();
    if (excited.length() == 0) {
      excited = "HAPPY " + name + "!!";
    }
    return sanitizeAscii(excited);
  } else if (days == 1) {
    return "1 DAY TO " + sanitizeAscii(name) + "!";
  } else if (days > 1) {
    return String(days) + " DAYS TO " + sanitizeAscii(name) + "!";
  } else {
    return sanitizeAscii(name) + " PASSED";
  }
}

inline String buildReminderText(const String& baseReminder, const Config& cfg, const tm& local, bool validTime) {
  if (!validTime || !cfg.enabled || !cfg.includeInReminder) {
    return baseReminder;
  }
  int days = getDaysRemaining(cfg, local);
  String cdMsg = formatCountdownMessage(cfg, days);

  // If user used template placeholder "{countdown}"
  int idx = baseReminder.indexOf("{countdown}");
  if (idx >= 0) {
    String res = baseReminder;
    res.replace("{countdown}", cdMsg);
    return res;
  }

  if (cfg.reminderMode == 1) { // Replace reminder text completely
    return cdMsg;
  }

  // Default: Append with separator " - "
  if (baseReminder.length() == 0) {
    return cdMsg;
  }
  return baseReminder + " - " + cdMsg;
}

} // namespace CountdownCore
