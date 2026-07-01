#pragma once

#include "NiusCam.h"

#include <WiFiUdp.h>

namespace NiusCam {

static const uint16_t kUdpPayloadBytes = 1200;
static const uint16_t kUdpDefaultPort = 5005;

#pragma pack(push, 1)
struct UdpFrameHeader {
  uint32_t magic;
  uint8_t version;
  uint8_t flags;
  uint16_t headerSize;
  uint32_t frameId;
  uint32_t timestampMs;
  uint32_t frameSize;
  uint32_t frameCrc32;
  uint16_t chunkIndex;
  uint16_t chunkCount;
  uint16_t payloadSize;
  uint16_t reserved;
};
#pragma pack(pop)

static_assert(sizeof(UdpFrameHeader) == 32,
              "NiusCam UDP v1 header must be 32 bytes");

class UdpFrameSender {
public:
  UdpFrameSender();
  UdpFrameSender(const UdpFrameSender &) = delete;
  UdpFrameSender &operator=(const UdpFrameSender &) = delete;
  Result begin(const IPAddress &destination,
               uint16_t destinationPort = kUdpDefaultPort,
               uint16_t localPort = 0, uint16_t packetIntervalUs = 0);
  void end();
  Result send(const Frame &frame);
  uint32_t frameId() const { return frameId_; }
  static uint32_t crc32(const uint8_t *data, size_t length);

private:
  WiFiUDP udp_;
  IPAddress destination_;
  uint16_t destinationPort_;
  uint32_t frameId_;
  uint16_t packetIntervalUs_;
  bool ready_;
};

} // namespace NiusCam

#define NIUSCAM_UDP_IMPLEMENTATION
#define NIUSCAM_OPTIONAL_INLINE inline
#include "NiusCamUdp.cpp"
#undef NIUSCAM_OPTIONAL_INLINE
#undef NIUSCAM_UDP_IMPLEMENTATION
