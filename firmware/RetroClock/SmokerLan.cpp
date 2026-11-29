#include "SmokerLan.h"

#include <WiFi.h>
#include <lwip/sockets.h>

namespace SmokerLan {
namespace {
constexpr uint16_t port = 39719;
int socketFd = -1;
SmokerElection::Group group;
uint32_t boundAddress = 0, lastBroadcast = 0, lastBind = 0;
uint8_t lastRank = 0;
bool lastReceiver = false;

sockaddr_in endpoint(uint32_t address) {
  sockaddr_in target{};
  target.sin_family = AF_INET;
  target.sin_port = htons(port);
  target.sin_addr.s_addr = address;
  return target;
}

bool open() {
  socketFd = lwip_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (socketFd < 0) return false;
  const int allowBroadcast = 1;
  const auto local = endpoint(INADDR_ANY);
  if (lwip_setsockopt(socketFd, SOL_SOCKET, SO_BROADCAST, &allowBroadcast, sizeof(allowBroadcast)) == 0 &&
      lwip_bind(socketFd, reinterpret_cast<const sockaddr*>(&local), sizeof(local)) == 0) return true;
  lwip_close(socketFd);
  socketFd = -1;
  return false;
}
}

SmokerElection::Decision service(uint32_t now, bool network, uint64_t id, uint8_t rank) {
  const uint32_t address = network ? static_cast<uint32_t>(WiFi.localIP()) : 0;
  if (boundAddress != address) {
    if (socketFd >= 0) {
      lwip_close(socketFd);
      socketFd = -1;
      boundAddress = 0;
      group.reset(id);
    }
    if (!address || now - lastBind < 1000) return {};
    lastBind = now;
    if (!open()) return {};
    group.reset(id);
    boundAddress = address;
    lastBroadcast = now - SmokerElection::heartbeatMs;
  }
  if (socketFd < 0) return {};

  const uint32_t mask = WiFi.subnetMask();
  if (!mask) return {};
  for (unsigned i = 0; i < 12; ++i) {
    sockaddr_in sender{};
    socklen_t senderLength = sizeof(sender);
    // The extra byte distinguishes an oversized datagram from a valid packet.
    uint8_t bytes[SmokerElection::packetSize + 1];
    const auto size = lwip_recvfrom(socketFd, bytes, sizeof(bytes), MSG_DONTWAIT,
                                    reinterpret_cast<sockaddr*>(&sender), &senderLength);
    if (size < 0) break;
    SmokerElection::Heartbeat beat;
    const uint32_t peerAddress = sender.sin_addr.s_addr;
    if (sender.sin_port == htons(port) && (peerAddress & mask) == (address & mask) &&
        beat.decode(bytes, static_cast<size_t>(size))) group.observe(beat, peerAddress, now);
  }

  const auto decision = group.choose(rank, now);
  if (rank != lastRank || decision.receive != lastReceiver ||
      now - lastBroadcast >= SmokerElection::heartbeatMs) {
    if (rank || lastRank) {
      SmokerElection::Heartbeat beat;
      beat.id = id;
      beat.rank = rank;
      beat.receiver = decision.receive;
      uint8_t bytes[SmokerElection::packetSize];
      beat.encode(bytes);
      const auto broadcast = endpoint((address & mask) | ~mask);
      lwip_sendto(socketFd, bytes, sizeof(bytes), MSG_DONTWAIT,
                  reinterpret_cast<const sockaddr*>(&broadcast), sizeof(broadcast));
    }
    lastRank = rank;
    lastReceiver = decision.receive;
    lastBroadcast = now;
  }
  return decision;
}
}
