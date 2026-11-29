#pragma once

// Pure, host-testable TempSpike packet/state/trend logic.
//
// TP96 decoding and the battery curve are derived from thermopro-ble:
// https://github.com/Bluetooth-Devices/thermopro-ble
// Copyright (c) 2022 J. Nick Koston, used under the MIT License.

#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace bean_tempspike {

struct DecodedPacket {
  uint8_t probe = 0;  // one-indexed
  float meatC = NAN;
  float ambientC = NAN;
  uint16_t batteryMillivolts = 0;
  float batteryPercent = NAN;
};

inline uint16_t readLittleEndian16(const uint8_t *bytes) {
  return static_cast<uint16_t>(bytes[0]) |
         static_cast<uint16_t>(bytes[1] << 8);
}

inline float tp96BatteryPercent(uint16_t voltage) {
  // Piecewise-linear points sampled from thermopro-ble's sigmoid curve. A
  // battery icon does not need hundredth-percent precision, and avoiding the
  // transcendental function saves meaningful flash on the fixed OTA slot.
  static const uint16_t millivolts[] = {
      1800, 2000, 2200, 2400, 2600, 2800, 3000};
  static const uint8_t percent[] = {0, 4, 19, 51, 84, 98, 100};
  if (voltage <= millivolts[0]) return percent[0];
  for (size_t i = 1; i < sizeof(millivolts) / sizeof(millivolts[0]); ++i) {
    if (voltage <= millivolts[i]) {
      const float position = static_cast<float>(voltage - millivolts[i - 1]) /
          static_cast<float>(millivolts[i] - millivolts[i - 1]);
      return percent[i - 1] + position * (percent[i] - percent[i - 1]);
    }
  }
  return 100.0f;
}

inline bool decodeTp96ManufacturerData(const uint8_t *data,
                                       size_t length,
                                       DecodedPacket &decoded) {
  if (data == nullptr || (length != 7U && length != 13U)) return false;

  const uint8_t probeZeroIndexed = data[0];
  const uint16_t meatRaw = readLittleEndian16(data + 1);
  const uint16_t batteryVoltage = readLittleEndian16(data + 3);
  const uint16_t ambientRaw = readLittleEndian16(data + 5);

  // The public parser accepts the 7-byte prefix and ignores the six trailing
  // bytes in the 13-byte variant. These broad sanity limits reject malformed
  // advertisements without narrowing the supported cooking range.
  if (probeZeroIndexed > 7U ||
      meatRaw > 530U ||
      ambientRaw > 530U ||
      batteryVoltage < 1000U ||
      batteryVoltage > 6000U) {
    return false;
  }

  decoded.probe = static_cast<uint8_t>(probeZeroIndexed + 1U);
  decoded.meatC = static_cast<float>(static_cast<int32_t>(meatRaw) - 30);
  decoded.ambientC =
      static_cast<float>(static_cast<int32_t>(ambientRaw) - 30);
  decoded.batteryMillivolts = batteryVoltage;
  decoded.batteryPercent = tp96BatteryPercent(batteryVoltage);
  return true;
}

inline bool decodeTp960Notification(const uint8_t* data, size_t length, DecodedPacket& decoded) {
  return data && length == 8 && data[0] == 0x10 &&
         decodeTp96ManufacturerData(data + 1, length - 1, decoded) && decoded.probe == 1;
}

struct AdvertisementFields {
  bool tp96 = false;
  const uint8_t* manufacturer = nullptr;
  size_t manufacturerLength = 0;

  bool read(const uint8_t* bytes, size_t length) {
    for (size_t pos = 0; pos < length;) {
      const size_t fieldLength = bytes[pos++];
      if (!fieldLength) break;
      if (fieldLength > length - pos) return false;
      const uint8_t type = bytes[pos];
      const uint8_t* field = bytes + pos + 1;
      const size_t size = fieldLength - 1;
      if ((type == 0x08 || type == 0x09) && size >= 4 &&
          field[0] == 'T' && field[1] == 'P' && field[2] == '9' && field[3] == '6') tp96 = true;
      if (type == 0xff && (size == 7 || size == 13)) {
        manufacturer = field;
        manufacturerLength = size;
      }
      pos += fieldLength;
    }
    return true;
  }
};

// A booster can send its name and temperatures in separate sections of the
// same GAP report. Parse each section so padding can't hide the response.
inline bool decodeTp96Advertisement(const uint8_t* bytes, size_t length,
                                    DecodedPacket& decoded,
                                    const uint8_t* response = nullptr, size_t responseLength = 0) {
  AdvertisementFields fields;
  return fields.read(bytes, length) && fields.read(response, responseLength) &&
         fields.tp96 && decodeTp96ManufacturerData(fields.manufacturer, fields.manufacturerLength, decoded);
}

inline uint32_t elapsedSince(uint32_t now, uint32_t then) {
  // Unsigned subtraction is intentionally rollover-safe.
  return now - then;
}

class ActivityTracker {
 public:
  ActivityTracker(uint32_t activationWindowMs,
                  uint32_t minimumConfirmationSpacingMs,
                  uint32_t staleAfterMs,
                  uint32_t exitAfterMs)
      : activationWindowMs_(activationWindowMs),
        minimumConfirmationSpacingMs_(minimumConfirmationSpacingMs),
        staleAfterMs_(staleAfterMs),
        exitAfterMs_(exitAfterMs) {}

  bool noteValidPacket(uint32_t now) {
    lastValidAt_ = now;
    hasValidPacket_ = true;

    if (inUse_) return false;

    if (candidateCount_ == 0U ||
        elapsedSince(now, candidateStartedAt_) > activationWindowMs_) {
      candidateStartedAt_ = now;
      lastConfirmationAt_ = now;
      candidateCount_ = 1U;
      return false;
    }

    // Do not let duplicate reports of the same BLE transmission satisfy both
    // confirmations. A later broadcast from the probe still activates quickly.
    if (elapsedSince(now, lastConfirmationAt_) <
        minimumConfirmationSpacingMs_) {
      return false;
    }

    lastConfirmationAt_ = now;
    if (candidateCount_ < 255U) ++candidateCount_;
    if (candidateCount_ < 2U) return false;

    inUse_ = true;
    return true;
  }

  bool update(uint32_t now) {
    if (!inUse_) {
      if (candidateCount_ != 0U &&
          elapsedSince(now, candidateStartedAt_) > activationWindowMs_) {
        candidateCount_ = 0U;
      }
      return false;
    }

    if (hasValidPacket_ &&
        elapsedSince(now, lastValidAt_) > exitAfterMs_) {
      inUse_ = false;
      candidateCount_ = 0U;
      return true;
    }

    return false;
  }

  bool inUse() const { return inUse_; }

  bool stale(uint32_t now) const {
    return inUse_ &&
           (!hasValidPacket_ ||
            elapsedSince(now, lastValidAt_) > staleAfterMs_);
  }

  bool fresh(uint32_t now) const {
    return inUse_ && hasValidPacket_ &&
           elapsedSince(now, lastValidAt_) <= staleAfterMs_;
  }

  bool hasValidPacket() const { return hasValidPacket_; }

  uint32_t ageMs(uint32_t now) const {
    return hasValidPacket_ ? elapsedSince(now, lastValidAt_) : UINT32_MAX;
  }

  void reset() {
    inUse_ = false;
    hasValidPacket_ = false;
    candidateCount_ = 0U;
    candidateStartedAt_ = 0U;
    lastConfirmationAt_ = 0U;
    lastValidAt_ = 0U;
  }

 private:
  uint32_t activationWindowMs_;
  uint32_t minimumConfirmationSpacingMs_;
  uint32_t staleAfterMs_;
  uint32_t exitAfterMs_;
  bool inUse_ = false;
  bool hasValidPacket_ = false;
  uint8_t candidateCount_ = 0U;
  uint32_t candidateStartedAt_ = 0U;
  uint32_t lastConfirmationAt_ = 0U;
  uint32_t lastValidAt_ = 0U;
};

struct TrendSample {
  uint32_t atMs = 0;
  int16_t meatTenthsC = 0;
  int16_t ambientTenthsC = 0;
};

enum class EtaStatus : uint8_t {
  Unavailable,
  Learning,
  Ready,
  Holding,
  Reached,
};

struct EtaEstimate {
  EtaStatus status = EtaStatus::Unavailable;
  float minutes = NAN;
  float slopeCPerHour = NAN;
  float fitQuality = NAN;
  float earlyMinutes = NAN;
  float lateMinutes = NAN;
};

template <size_t Capacity>
class TrendHistory {
 public:
  bool add(uint32_t now,
           float meatC,
           float ambientC,
           uint32_t minimumSpacingMs) {
    if (isnan(meatC) || isnan(ambientC)) return false;
    if (count_ != 0U &&
        elapsedSince(now, newest().atMs) < minimumSpacingMs) {
      return false;
    }

    TrendSample &sample = samples_[next_];
    sample.atMs = now;
    sample.meatTenthsC =
        static_cast<int16_t>(lroundf(meatC * 10.0f));
    sample.ambientTenthsC =
        static_cast<int16_t>(lroundf(ambientC * 10.0f));
    next_ = (next_ + 1U) % Capacity;
    if (count_ < Capacity) ++count_;
    return true;
  }

  void clear() {
    next_ = 0U;
    count_ = 0U;
  }

  size_t size() const { return count_; }

  const TrendSample &oldest(size_t chronologicalIndex) const {
    const size_t first = count_ == Capacity ? next_ : 0U;
    return samples_[(first + chronologicalIndex) % Capacity];
  }

  const TrendSample &newest() const {
    const size_t index = next_ == 0U ? Capacity - 1U : next_ - 1U;
    return samples_[index];
  }

  EtaEstimate estimate(uint32_t now,
                       float targetC,
                       uint32_t fitWindowMs,
                       uint32_t minimumFitSpanMs,
                       float latestC = NAN) const {
    EtaEstimate result;
    if (count_ == 0U || isnan(targetC)) return result;

    const float currentC = isnan(latestC) ? newest().meatTenthsC / 10.0f : latestC;
    if (currentC >= targetC) {
      result.status = EtaStatus::Reached;
      result.minutes = 0.0f;
      return result;
    }

    size_t used = 0U;
    double sumX = 0.0;
    double sumY = 0.0;
    uint32_t oldestAgeMs = 0U;

    for (size_t i = 0; i < count_; ++i) {
      const TrendSample &sample = oldest(i);
      const uint32_t ageMs = elapsedSince(now, sample.atMs);
      if (ageMs > fitWindowMs) continue;

      const double xMinutes =
          -static_cast<double>(ageMs) / 60000.0;
      const double yC = sample.meatTenthsC / 10.0;
      sumX += xMinutes;
      sumY += yC;
      if (ageMs > oldestAgeMs) oldestAgeMs = ageMs;
      ++used;
    }

    if (used < 6U || oldestAgeMs < minimumFitSpanMs) {
      result.status = EtaStatus::Learning;
      return result;
    }

    const double meanX = sumX / used;
    const double meanY = sumY / used;
    double ssXX = 0.0;
    double ssXY = 0.0;
    double ssYY = 0.0;

    for (size_t i = 0; i < count_; ++i) {
      const TrendSample &sample = oldest(i);
      const uint32_t ageMs = elapsedSince(now, sample.atMs);
      if (ageMs > fitWindowMs) continue;

      const double x =
          -static_cast<double>(ageMs) / 60000.0;
      const double y = sample.meatTenthsC / 10.0;
      const double dx = x - meanX;
      const double dy = y - meanY;
      ssXX += dx * dx;
      ssXY += dx * dy;
      ssYY += dy * dy;
    }

    if (ssXX <= 0.0 || ssYY <= 0.0) {
      result.status = EtaStatus::Holding;
      return result;
    }

    const double slopeCPerMinute = ssXY / ssXX;
    const double fitQuality = (ssXY * ssXY) / (ssXX * ssYY);
    result.slopeCPerHour =
        static_cast<float>(slopeCPerMinute * 60.0);
    result.fitQuality =
        static_cast<float>(fitQuality < 0.0
                               ? 0.0
                               : (fitQuality > 1.0 ? 1.0 : fitQuality));

    // Below roughly 0.3 C/hour, the cook is effectively holding/stalling.
    if (slopeCPerMinute < 0.005) {
      result.status = EtaStatus::Holding;
      return result;
    }

    // A noisy/reversing trend should learn longer instead of printing a
    // confidently wrong countdown.
    if (fitQuality < 0.35) {
      result.status = EtaStatus::Learning;
      return result;
    }

    const double etaMinutes = (targetC - currentC) / slopeCPerMinute;
    if (etaMinutes < 0.0) {
      result.status = EtaStatus::Reached;
      result.minutes = 0.0f;
    } else if (etaMinutes > 2160.0) {
      result.status = EtaStatus::Holding;
    } else {
      result.status = EtaStatus::Ready;
      result.minutes = static_cast<float>(etaMinutes);
      // Vary the fitted slope by two standard errors. This describes the
      // recent trend's spread; future changes in heating are outside the fit.
      const double residual = fmax(0.0, ssYY - ssXY * slopeCPerMinute);
      const double spread = 2.0 * sqrt(residual / (used - 2U) / ssXX);
      const double remainingC = targetC - currentC;
      result.earlyMinutes = static_cast<float>(remainingC / (slopeCPerMinute + spread));
      const double slowerSlope = slopeCPerMinute - spread;
      if (slowerSlope > 0.005 && remainingC / slowerSlope <= 2160.0) {
        result.lateMinutes = static_cast<float>(remainingC / slowerSlope);
      }
    }
    return result;
  }

 private:
  TrendSample samples_[Capacity] = {};
  size_t next_ = 0U;
  size_t count_ = 0U;
};

}  // namespace bean_tempspike
