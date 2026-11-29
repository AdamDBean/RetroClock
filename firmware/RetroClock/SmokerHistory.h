#pragma once

#ifdef CLOCK_SMOKER
#include <LittleFS.h>
#include <esp_rom_crc.h>
#include "TempSpikeCore.h"

namespace SmokerHistory {

struct Header {
  int64_t firstEpoch = 0;
  int64_t manualEpoch = 0;
  uint32_t lastOffsetMs = 0;
  uint32_t generation = 0;
  uint32_t count = 0;
  uint32_t magic = 0x534d4b31; // File format version 1.
  uint8_t address[6] = {};
  uint8_t addressKnown = 0;
  uint8_t reserved = 0;
};

const char* path(unsigned slot) {
  return slot == 0 ? "/smoker-cook-a.dat" : "/smoker-cook-b.dat";
}

template<class T>
bool readRecord(File& file, T& record, uint32_t& checksum) {
  auto* bytes = reinterpret_cast<uint8_t*>(&record);
  if (file.read(bytes, sizeof(record)) != sizeof(record)) return false;
  checksum = esp_rom_crc32_le(checksum, bytes, sizeof(record));
  return true;
}

template<class T>
bool writeRecord(File& file, const T& record, uint32_t& checksum) {
  const auto* bytes = reinterpret_cast<const uint8_t*>(&record);
  if (file.write(bytes, sizeof(record)) != sizeof(record)) return false;
  checksum = esp_rom_crc32_le(checksum, bytes, sizeof(record));
  return true;
}

template<size_t Capacity>
bool validate(unsigned slot, Header& header) {
  using bean_tempspike::TrendSample;
  File file = LittleFS.open(path(slot), "r");
  uint32_t checksum = 0;
  if (!file || !readRecord(file, header, checksum) || header.magic != Header{}.magic ||
      !header.count || header.count > Capacity || header.firstEpoch < 1704067200 ||
      header.manualEpoch < 0 || header.addressKnown > 1 ||
      file.size() != sizeof(Header) + header.count * sizeof(TrendSample) + sizeof(checksum)) return false;
  uint32_t previous = 0;
  for (uint32_t i = 0; i < header.count; ++i) {
    TrendSample sample;
    if (!readRecord(file, sample, checksum) ||
        (i && (sample.atMs < previous || sample.atMs - previous < 60000)) ||
        sample.atMs > header.lastOffsetMs ||
        sample.meatTenthsC < -300 || sample.meatTenthsC > 5000 ||
        sample.ambientTenthsC < -300 || sample.ambientTenthsC > 5000) return false;
    previous = sample.atMs;
  }
  uint32_t stored = 0;
  return previous == header.lastOffsetMs &&
         file.read(reinterpret_cast<uint8_t*>(&stored), sizeof(stored)) == sizeof(stored) && stored == checksum;
}

template<size_t Capacity>
bool load(unsigned slot, const Header& header, uint32_t anchor, bean_tempspike::TrendHistory<Capacity>& history) {
  File file = LittleFS.open(path(slot), "r");
  if (!file || !file.seek(sizeof(Header))) return false;
  for (uint32_t i = 0; i < header.count; ++i) {
    bean_tempspike::TrendSample sample;
    if (file.read(reinterpret_cast<uint8_t*>(&sample), sizeof(sample)) != sizeof(sample)) {
      history.clear();
      return false;
    }
    history.add(anchor + sample.atMs, sample.meatTenthsC / 10.0f, sample.ambientTenthsC / 10.0f, 60000);
  }
  return history.size() == header.count;
}

template<size_t Capacity>
bool save(unsigned slot, const Header& header, uint32_t anchor,
          const bean_tempspike::TrendHistory<Capacity>& history) {
  File file = LittleFS.open(path(slot), "w");
  uint32_t checksum = 0;
  if (!file || !writeRecord(file, header, checksum)) return false;
  for (size_t i = 0; i < history.size(); ++i) {
    auto sample = history.oldest(i);
    sample.atMs -= anchor;
    if (!writeRecord(file, sample, checksum)) return false;
  }
  if (file.write(reinterpret_cast<const uint8_t*>(&checksum), sizeof(checksum)) != sizeof(checksum)) return false;
  file.close();
  Header checked;
  return validate<Capacity>(slot, checked) && checked.generation == header.generation;
}

}
#endif
