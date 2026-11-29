#pragma once
#include "GatewayRegistry.h"

// Pure request helpers shared by the firmware and host regression tests.
namespace Integration {
inline String formEncode(const char* value) {
  String out;
  const char* hex = "0123456789ABCDEF";
  for (const unsigned char* p = (const unsigned char*)value; *p; ++p) {
    const unsigned char c = *p;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') out += char(c);
    else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
  }
  return out;
}

inline bool unsignedInt(const char* text, unsigned maximum, int& value) {
  if (!text || !*text) return false;
  unsigned n = 0;
  for (const char* p = text; *p; ++p) {
    if (*p < '0' || *p > '9') return false;
    unsigned digit = *p - '0';
    if (digit > maximum || n > (maximum - digit) / 10) return false;
    n = n * 10 + digit;
  }
  value = int(n); return true;
}

inline bool boolean(const char* text, bool& value) {
  if (!strcasecmp(text, "true") || !strcmp(text, "1") || !strcasecmp(text, "on")) {value = true; return true;}
  if (!strcasecmp(text, "false") || !strcmp(text, "0") || !strcasecmp(text, "off")) {value = false; return true;}
  return false;
}

// Resolve the complete list BEFORE executing anything. An unknown/ambiguous
// name must never become a local write, a partial match, or an empty success.
inline bool select(const Gateway::Registry& registry, const char* targets,
                   bool selected[Gateway::MAX_CLOCKS], String& error) {
  memset(selected, 0, Gateway::MAX_CLOCKS * sizeof(bool));
  if (!targets || !*targets || strlen(targets) > 512) {error = "Empty or oversized clock target."; return false;}
  const char* start = targets;
  while (true) {
    const char* end = strchr(start, ',');
    if (!end) end = start + strlen(start);
    while (start < end && *start == ' ') ++start;
    while (end > start && end[-1] == ' ') --end;
    size_t len = end - start;
    char token[65];
    if (!len || len >= sizeof(token)) {error = "Invalid clock target list."; return false;}
    memcpy(token, start, len); token[len] = 0;
    if (!strcasecmp(token, "all")) {
      if (start != targets || targets[len] != 0) {error = "Use all by itself."; return false;}
      for (size_t i = 0; i < registry.size(); ++i) selected[i] = true;
    } else {
      int match = -1;
      // MAC identity takes precedence over display names.
      for (size_t i = 0; i < registry.size(); ++i) {
        const auto* d = registry.get(i);
        if (!strcasecmp(token, d->mac)) {match = int(i); break;}
      }
      if (match < 0) for (size_t i = 0; i < registry.size(); ++i) {
        const auto* d = registry.get(i);
        bool matches = !strcasecmp(token, "local") ? d->isLocal : !strcasecmp(token, d->name);
        if (matches) {
          if (match >= 0) {error = "Ambiguous clock name; use its MAC address."; return false;}
          match = int(i);
        }
      }
      if (match < 0) {error = "Unknown clock target; no commands sent."; return false;}
      selected[match] = true;
    }
    const char* comma = strchr(start, ',');
    if (!comma) break;
    start = comma + 1;
  }
  for (size_t i = 0; i < registry.size(); ++i) if (selected[i]) return true;
  error = "No clocks enrolled."; return false;
}

inline int deliveryCode(const Gateway::DispatchResult* results, size_t count) {
  size_t delivered = 0;
  for (size_t i = 0; i < count; ++i) if (results[i].success) ++delivered;
  return count && delivered == count ? 200 : (delivered ? 207 : 503);
}
}
