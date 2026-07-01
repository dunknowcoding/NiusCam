# NiusCam UDP frame protocol v1

Each UDP datagram contains a packed 32-byte little-endian header followed by at most 1200 bytes of JPEG data. Default destination port: `5005`.

| Offset | Type | Field |
| ---: | --- | --- |
| 0 | `uint32` | Magic: bytes `NIUS` |
| 4 | `uint8` | Version: `1` |
| 5 | `uint8` | Flags; bit 0 marks the final chunk |
| 6 | `uint16` | Header size: `32` |
| 8 | `uint32` | Monotonic frame ID |
| 12 | `uint32` | Sender `millis()` timestamp |
| 16 | `uint32` | Complete frame size |
| 20 | `uint32` | Complete-frame IEEE CRC32 |
| 24 | `uint16` | Zero-based chunk index |
| 26 | `uint16` | Chunk count |
| 28 | `uint16` | Payload size in this datagram |
| 30 | `uint16` | Reserved; zero |

Receivers group packets by sender and frame ID, reject inconsistent metadata, place payload at `chunkIndex * 1200`, and display only after every chunk arrives and CRC32 matches. A newer frame may evict an incomplete older frame. UDP provides no confidentiality, authentication, congestion control, retransmission, or delivery guarantee.

`UdpFrameSender` retries a datagram up to five times with short backoff when the Wi-Fi transmit queue is busy. `begin()` accepts an optional final inter-packet interval in microseconds; it defaults to zero for maximum throughput and can be tuned for congested networks.
