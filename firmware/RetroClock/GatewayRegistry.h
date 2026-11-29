#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#ifdef ARDUINO
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#else
#include <string>
class String : public std::string {
public:
    String() : std::string() {}
    String(const char* s) : std::string(s ? s : "") {}
    String(const std::string& s) : std::string(s) {}
    String(int v) : std::string(std::to_string(v)) {}
    String(unsigned int v) : std::string(std::to_string(v)) {}
    String(long v) : std::string(std::to_string(v)) {}
    String(unsigned long v) : std::string(std::to_string(v)) {}
    String(bool v) : std::string(v ? "true" : "false") {}
    int toInt() const { try { return std::stoi(*this); } catch (...) { return 0; } }
    int indexOf(char c, size_t from = 0) const {
        auto pos = find(c, from);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    String substring(size_t from, size_t to = std::string::npos) const {
        if (to == std::string::npos) return substr(from);
        return substr(from, to - from);
    }
};
#endif

namespace Gateway {

static const size_t MAX_CLOCKS = 8;
static const size_t MAC_LEN = 18;       // "AA:BB:CC:DD:EE:FF" + null
static const size_t NAME_LEN = 33;      // 32 chars + null
static const size_t HOST_LEN = 33;      // 32 chars + null
static const size_t IP_LEN = 16;        // "255.255.255.255" + null
static const size_t KEY_LEN = 33;       // 32 hex chars + null

struct ClockDevice {
    char mac[MAC_LEN];
    char name[NAME_LEN];
    char hostname[HOST_LEN];
    char lastIp[IP_LEN];
    char apiKey[KEY_LEN];
    bool isLocal;
    bool online;
    uint32_t lastSeenMs;

    ClockDevice() {
        memset(mac, 0, sizeof(mac));
        memset(name, 0, sizeof(name));
        memset(hostname, 0, sizeof(hostname));
        memset(lastIp, 0, sizeof(lastIp));
        memset(apiKey, 0, sizeof(apiKey));
        isLocal = false;
        online = false;
        lastSeenMs = 0;
    }
};

struct DispatchResult {
    char mac[MAC_LEN];
    char name[NAME_LEN];
    bool success;
    int httpCode;
    char message[64];

    DispatchResult() {
        memset(mac, 0, sizeof(mac));
        memset(name, 0, sizeof(name));
        success = false;
        httpCode = 0;
        memset(message, 0, sizeof(message));
    }
};

class Registry {
public:
    Registry() : count(0) {}

    size_t size() const { return count; }

    const ClockDevice* get(size_t index) const {
        if (index >= count) return nullptr;
        return &devices[index];
    }

    ClockDevice* getMutable(size_t index) {
        if (index >= count) return nullptr;
        return &devices[index];
    }

    int findByMac(const char* mac) const {
        if (!mac || !*mac) return -1;
        for (size_t i = 0; i < count; ++i) {
            if (strcasecmp(devices[i].mac, mac) == 0) return (int)i;
        }
        return -1;
    }

    int findByHostname(const char* host) const {
        if (!host || !*host) return -1;
        for (size_t i = 0; i < count; ++i) {
            if (strcasecmp(devices[i].hostname, host) == 0) return (int)i;
        }
        return -1;
    }

    int findByName(const char* name) const {
        if (!name || !*name) return -1;
        for (size_t i = 0; i < count; ++i) {
            if (strcasecmp(devices[i].name, name) == 0) return (int)i;
        }
        return -1;
    }

    bool setLocalClock(const char* mac, const char* name, const char* host, const char* ip, const char* key) {
        if (!mac || !*mac) return false;
        int idx = findByMac(mac);
        if (idx < 0) {
            if (count >= MAX_CLOCKS) return false;
            idx = (int)count++;
        }
        ClockDevice& dev = devices[idx];
        copySafe(dev.mac, mac, MAC_LEN);
        copySafe(dev.name, (name && *name) ? name : "Local Clock", NAME_LEN);
        copySafe(dev.hostname, host ? host : "", HOST_LEN);
        copySafe(dev.lastIp, ip ? ip : "", IP_LEN);
        copySafe(dev.apiKey, key ? key : "", KEY_LEN);
        dev.isLocal = true;
        dev.online = true;
        dev.lastSeenMs = 0;
        return true;
    }

    bool enrollOrUpdate(const char* mac, const char* name, const char* host, const char* ip, const char* key) {
        if (!mac || !*mac) return false;
        int idx = findByMac(mac);
        if (idx < 0) {
            if (count >= MAX_CLOCKS) return false;
            idx = (int)count++;
        }
        ClockDevice& dev = devices[idx];
        copySafe(dev.mac, mac, MAC_LEN);
        if (name && *name) copySafe(dev.name, name, NAME_LEN);
        else if (!dev.name[0]) copySafe(dev.name, "Retro Clock", NAME_LEN);

        if (host && *host) copySafe(dev.hostname, host, HOST_LEN);
        if (ip && *ip) copySafe(dev.lastIp, ip, IP_LEN);
        if (key && *key) copySafe(dev.apiKey, key, KEY_LEN);
        dev.online = true;
        return true;
    }

    bool setFriendlyName(const char* mac, const char* name) {
        if (!mac || !*mac || !name || !*name) return false;
        int idx = findByMac(mac);
        if (idx < 0) return false;
        copySafe(devices[idx].name, name, NAME_LEN);
        return true;
    }

    bool remove(const char* mac) {
        int idx = findByMac(mac);
        if (idx < 0) return false;
        if (devices[idx].isLocal) return false; // Cannot remove local clock

        for (size_t i = idx; i + 1 < count; ++i) {
            devices[i] = devices[i + 1];
        }
        count--;
        return true;
    }

    bool updateStatus(const char* mac, bool online, const char* currentIp = nullptr) {
        int idx = findByMac(mac);
        if (idx < 0) return false;
        devices[idx].online = online;
        if (currentIp && *currentIp) {
            copySafe(devices[idx].lastIp, currentIp, IP_LEN);
        }
        return true;
    }

    // Generates JSON summary for web UI without exposing secrets.
    String toJson(bool maskSecrets = true) const {
        String json = "[";
        for (size_t i = 0; i < count; ++i) {
            if (i > 0) json += ",";
            const ClockDevice& dev = devices[i];
            json += "{\"mac\":\"";
            json += dev.mac;
            json += "\",\"name\":\"";
            json += escapeJson(dev.name);
            json += "\",\"hostname\":\"";
            json += dev.hostname;
            json += "\",\"ip\":\"";
            json += dev.lastIp;
            json += "\",\"isLocal\":";
            json += dev.isLocal ? "true" : "false";
            json += ",\"online\":";
            json += dev.online ? "true" : "false";
            if (!maskSecrets) {
                json += ",\"apiKey\":\"";
                json += dev.apiKey;
                json += "\"";
            }
            json += "}";
        }
        json += "]";
        return json;
    }

    // Format for NVS storage: pipe-delimited record per peer (excluding local clock)
    // Format: MAC|NAME|HOSTNAME|IP|KEY
    String serializeNvs() const {
        String out = "";
        for (size_t i = 0; i < count; ++i) {
            if (devices[i].isLocal) continue;
            if (out.length() > 0) out += "\n";
            out += devices[i].mac;
            out += "|";
            out += devices[i].name;
            out += "|";
            out += devices[i].hostname;
            out += "|";
            out += devices[i].lastIp;
            out += "|";
            out += devices[i].apiKey;
        }
        return out;
    }

    bool deserializeNvs(const char* str) {
        if (!str) return false;
        const char* p = str;
        while (*p) {
            char line[256];
            size_t len = 0;
            while (*p && *p != '\n' && len < sizeof(line) - 1) {
                line[len++] = *p++;
            }
            if (*p == '\n') p++;
            line[len] = '\0';
            if (len == 0) continue;

            char mac[MAC_LEN] = {0};
            char name[NAME_LEN] = {0};
            char host[HOST_LEN] = {0};
            char ip[IP_LEN] = {0};
            char key[KEY_LEN] = {0};

            int part = 0;
            size_t partLen = 0;
            for (size_t i = 0; i <= len; ++i) {
                char c = line[i];
                if (c == '|' || c == '\0') {
                    if (part == 0) copySafe(mac, line + i - partLen, partLen + 1);
                    else if (part == 1) copySafe(name, line + i - partLen, partLen + 1);
                    else if (part == 2) copySafe(host, line + i - partLen, partLen + 1);
                    else if (part == 3) copySafe(ip, line + i - partLen, partLen + 1);
                    else if (part == 4) copySafe(key, line + i - partLen, partLen + 1);
                    part++;
                    partLen = 0;
                } else {
                    partLen++;
                }
            }
            if (part >= 5 && isValidMac(mac) && isValidKey(key)) {
                enrollOrUpdate(mac, name, host, ip, key);
            }
        }
        return true;
    }

    static bool isHexChar(char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    }

    static bool isValidMac(const char* mac) {
        if (!mac) return false;
        size_t len = strlen(mac);
        if (len == 17) {
            for (size_t i = 0; i < 17; ++i) {
                if (i % 3 == 2) {
                    if (mac[i] != ':' && mac[i] != '-') return false;
                } else {
                    if (!isHexChar(mac[i])) return false;
                }
            }
            return true;
        } else if (len == 12) {
            for (size_t i = 0; i < 12; ++i) {
                if (!isHexChar(mac[i])) return false;
            }
            return true;
        }
        return false;
    }

    static bool isValidKey(const char* key) {
        if (!key) return false;
        size_t len = strlen(key);
        if (len != 32) return false;
        for (size_t i = 0; i < 32; ++i) {
            if (!isHexChar(key[i])) return false;
        }
        return true;
    }

    static String formatDispatchResults(const DispatchResult* results, size_t resultCount) {
        size_t okCount = 0;
        for (size_t i = 0; i < resultCount; ++i) {
            if (results[i].success) okCount++;
        }
        bool allOk = (resultCount > 0 && okCount == resultCount);
        bool anyOk = (okCount > 0);

        String json = "{\"status\":\"";
        json += allOk ? "ok" : (anyOk ? "partial" : "failed");
        json += "\",\"delivered\":";
        json += String(int(okCount));
        json += ",\"total\":";
        json += String(int(resultCount));
        json += ",\"results\":[";
        for (size_t i = 0; i < resultCount; ++i) {
            if (i > 0) json += ",";
            json += "{\"name\":\"";
            json += escapeJson(results[i].name);
            json += "\",\"mac\":\"";
            json += results[i].mac;
            json += "\",\"success\":";
            json += results[i].success ? "true" : "false";
            json += ",\"httpCode\":";
            json += String(results[i].httpCode);
            json += ",\"message\":\"";
            json += escapeJson(results[i].message);
            json += "\"}";
        }
        json += "]}";
        return json;
    }

private:
    ClockDevice devices[MAX_CLOCKS];
    size_t count;

    static void copySafe(char* dest, const char* src, size_t maxLen) {
        if (!dest || maxLen == 0) return;
        if (!src) { dest[0] = '\0'; return; }
        size_t i = 0;
        for (; i < maxLen - 1 && src[i] != '\0'; ++i) {
            dest[i] = src[i];
        }
        dest[i] = '\0';
    }

    static String escapeJson(const char* s) {
        if (!s) return "";
        String out = "";
        for (size_t i = 0; s[i]; ++i) {
            char c = s[i];
            if (c == '"' || c == '\\') {
                out += '\\';
                out += c;
            } else if (c >= 32 && c <= 126) {
                out += c;
            }
        }
        return out;
    }
};

} // namespace Gateway
