#ifdef NIUSCAM_UDP_IMPLEMENTATION

#include "NiusCamUdp.h"

#include <esp_rom_crc.h>

namespace NiusCam {

static const uint32_t kMagic = 0x5355494EUL; // "NIUS" on the wire.

NIUSCAM_OPTIONAL_INLINE UdpFrameSender::UdpFrameSender()
    : destination_(), destinationPort_(0), frameId_(0), packetIntervalUs_(0),
      ready_(false) {}

NIUSCAM_OPTIONAL_INLINE Result
UdpFrameSender::begin(const IPAddress &destination, uint16_t destinationPort,
                      uint16_t localPort, uint16_t packetIntervalUs) {
  end();
  if (destinationPort == 0)
    return Result(Error::InvalidArgument);
  if (!udp_.begin(localPort))
    return Result(Error::NetworkFailed);
  destination_ = destination;
  destinationPort_ = destinationPort;
  packetIntervalUs_ = packetIntervalUs;
  ready_ = true;
  return Result();
}

NIUSCAM_OPTIONAL_INLINE void UdpFrameSender::end() {
  if (ready_)
    udp_.stop();
  ready_ = false;
}

NIUSCAM_OPTIONAL_INLINE uint32_t UdpFrameSender::crc32(const uint8_t *data,
                                                       size_t length) {
  return esp_rom_crc32_le(0, data, length);
}

NIUSCAM_OPTIONAL_INLINE Result UdpFrameSender::send(const Frame &frame) {
  if (!ready_)
    return Result(Error::InvalidState);
  if (!frame || frame.size() == 0)
    return Result(Error::InvalidArgument);
  if (frame.nativeFormat() != PIXFORMAT_JPEG)
    return Result(Error::Unsupported);
  const size_t countValue =
      (frame.size() + kUdpPayloadBytes - 1) / kUdpPayloadBytes;
  if (countValue > UINT16_MAX)
    return Result(Error::Unsupported);
  const uint16_t count = static_cast<uint16_t>(countValue);
  uint8_t discard[64];
  while (udp_.parsePacket() > 0) {
    while (udp_.available() > 0)
      udp_.read(discard,
                min(static_cast<int>(sizeof(discard)), udp_.available()));
  }
  const uint32_t frameCrc = crc32(frame.data(), frame.size());
  const uint32_t id = ++frameId_;
  const uint32_t timestamp = millis();
  for (uint16_t index = 0; index < count; ++index) {
    const size_t offset = static_cast<size_t>(index) * kUdpPayloadBytes;
    const uint16_t payload = static_cast<uint16_t>(
        min(static_cast<size_t>(kUdpPayloadBytes), frame.size() - offset));
    UdpFrameHeader header = {kMagic,
                             1,
                             static_cast<uint8_t>(index + 1 == count ? 1 : 0),
                             sizeof(UdpFrameHeader),
                             id,
                             timestamp,
                             static_cast<uint32_t>(frame.size()),
                             frameCrc,
                             index,
                             count,
                             payload,
                             0};
    bool delivered = false;
    for (uint8_t attempt = 0; attempt < 5 && !delivered; ++attempt) {
      if (udp_.beginPacket(destination_, destinationPort_) &&
          udp_.write(reinterpret_cast<const uint8_t *>(&header),
                     sizeof(header)) == sizeof(header) &&
          udp_.write(frame.data() + offset, payload) == payload &&
          udp_.endPacket()) {
        delivered = true;
      } else {
        delay(1U << attempt);
      }
    }
    if (!delivered)
      return Result(Error::NetworkFailed);
    if (packetIntervalUs_)
      delayMicroseconds(packetIntervalUs_);
    delay(0);
  }
  return Result();
}

} // namespace NiusCam

#endif // NIUSCAM_UDP_IMPLEMENTATION
