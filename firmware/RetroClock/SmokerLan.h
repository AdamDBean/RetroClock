#pragma once
#include "SmokerElection.h"

namespace SmokerLan {
SmokerElection::Decision service(uint32_t now, bool network, uint64_t id, uint8_t rank);
}
