#pragma once

#include <stddef.h>
#include <stdint.h>

namespace SmokerElection {
enum class Role : uint8_t { Off, Display, Automatic, Preferred };

constexpr uint32_t heartbeatMs = 1500;
constexpr uint32_t peerTimeoutMs = 7000;
constexpr uint32_t claimDelayMs = 3000;
constexpr size_t packetSize = 12;

inline uint8_t priority(Role role) {
  if (role == Role::Preferred) return 2;
  return role == Role::Automatic ? 1 : 0;
}

struct Heartbeat {
  uint64_t id = 0;
  uint8_t rank = 0;
  bool receiver = false;

  void encode(uint8_t (&bytes)[packetSize]) const {
    bytes[0] = 'R'; bytes[1] = 'C'; bytes[2] = 'S'; bytes[3] = '1';
    bytes[4] = rank;
    bytes[5] = receiver ? 1 : 0;
    for (size_t i = 0; i < 6; ++i) bytes[i + 6] = static_cast<uint8_t>(id >> (8 * i));
  }

  bool decode(const uint8_t* bytes, size_t length) {
    if (length != packetSize || bytes[0] != 'R' || bytes[1] != 'C' ||
        bytes[2] != 'S' || bytes[3] != '1' || bytes[4] > 2 || bytes[5] > 1 ||
        (!bytes[4] && bytes[5])) return false;
    id = 0;
    for (size_t i = 0; i < 6; ++i) id |= static_cast<uint64_t>(bytes[i + 6]) << (8 * i);
    rank = bytes[4];
    receiver = bytes[5] == 1;
    return id != 0;
  }
};

struct Decision {
  bool receive = false;
  uint32_t source = 0;
};

class Group {
 public:
  void reset(uint64_t self) {
    self_ = self & 0xffffffffffffULL;
    for (auto& peer : peers_) peer = Peer{};
    receiving_ = pending_ = false;
  }

  void observe(const Heartbeat& beat, uint32_t address, uint32_t now) {
    if (!beat.id || beat.id == self_ || !address) return;
    Peer* slot = nullptr;
    for (auto& peer : peers_) {
      if (peer.beat.id == beat.id) {
        slot = &peer;
        break;
      }
      if (!slot && (!peer.beat.id || now - peer.seen > peerTimeoutMs)) slot = &peer;
    }
    if (!slot) return;
    slot->beat = beat;
    slot->address = address;
    slot->seen = now;
  }

  Decision choose(uint8_t rank, uint32_t now) {
    Peer winner;
    if (rank) {
      winner.beat.id = self_;
      winner.beat.rank = rank;
      winner.beat.receiver = receiving_;
    }
    for (const auto& peer : peers_) {
      if (peer.beat.rank && now - peer.seen <= peerTimeoutMs &&
          outranks(peer.beat, winner.beat)) winner = peer;
    }

    Decision result;
    if (rank && winner.beat.id == self_) {
      if (!pending_) {
        pending_ = true;
        pendingSince_ = now;
      }
      receiving_ = receiving_ || now - pendingSince_ >= claimDelayMs;
      result.receive = receiving_;
    } else {
      pending_ = receiving_ = false;
      if (winner.beat.receiver) result.source = winner.address;
    }
    return result;
  }

 private:
  struct Peer {
    Heartbeat beat;
    uint32_t address = 0;
    uint32_t seen = 0;
  };

  static bool outranks(const Heartbeat& peer, const Heartbeat& current) {
    if (peer.receiver != current.receiver) return peer.receiver;
    if (peer.rank != current.rank) return peer.rank > current.rank;
    return peer.id < current.id;
  }

  uint64_t self_ = 0;
  Peer peers_[16];
  bool receiving_ = false, pending_ = false;
  uint32_t pendingSince_ = 0;
};
}
