#pragma once
#include "TempSpikeCore.h"

namespace SmokerDirect {
struct Peer {
  // Keep the on-disk address in the same MSB-first order as the previous receiver.
  uint8_t address[6] = {};
  uint8_t addressType = 0;
};
struct Sample {
  bean_tempspike::DecodedPacket data;
  Peer peer;
  uint32_t at = 0;
};

bool begin();
void service(bool enabled);
bool canConnect(uint32_t now);
void connect(const Peer& peer, uint32_t now);
bool busy();
bool takeSample(Sample& sample);
const char* stateName();
uint32_t replies();
uint32_t attempts();
const char* failure();
}
