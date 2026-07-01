# NiusCam UDP frame protocol v1

NiusCam UDP v1 transports one sensor-produced JPEG as a series of independent
UDP datagrams. It is designed for low-latency unicast on a controlled local
network. It is not a reliable transport: incomplete frames are discarded rather
than repaired or displayed.

The default destination port is **5005**.

## Datagram layout

Every datagram contains:

```text
┌──────────────────────────────┬───────────────────────────────┐
│ 32-byte NiusCam header       │ 1-1200 bytes of JPEG payload │
└──────────────────────────────┴───────────────────────────────┘
```

The packed header is exactly 32 bytes. All multi-byte integer fields are
little-endian.

| Offset | Size | Type | Field | Requirement |
| ---: | ---: | --- | --- | --- |
| 0 | 4 | `uint32` | `magic` | Bytes `NIUS` (`4E 49 55 53`) |
| 4 | 1 | `uint8` | `version` | `1` |
| 5 | 1 | `uint8` | `flags` | Bit 0 set on the final chunk; other bits zero |
| 6 | 2 | `uint16` | `headerSize` | `32` |
| 8 | 4 | `uint32` | `frameId` | Monotonically incremented by the sender, wrapping naturally |
| 12 | 4 | `uint32` | `timestampMs` | Sender `millis()` captured once for the complete frame |
| 16 | 4 | `uint32` | `frameSize` | Complete JPEG length in bytes |
| 20 | 4 | `uint32` | `frameCrc32` | CRC32 over the complete JPEG, not including headers |
| 24 | 2 | `uint16` | `chunkIndex` | Zero-based chunk number |
| 26 | 2 | `uint16` | `chunkCount` | Number of chunks in the complete frame |
| 28 | 2 | `uint16` | `payloadSize` | Payload bytes in this datagram, 1-1200 |
| 30 | 2 | `uint16` | `reserved` | `0` in version 1 |

The payload for a valid packet belongs at:

```text
frameBufferOffset = chunkIndex * 1200
```

Every chunk except the final chunk normally carries 1200 bytes. The final chunk
carries the remaining bytes and has flag bit 0 set.

## CRC32

`frameCrc32` is the value produced by the ESP32 ROM little-endian CRC32 routine
with initial value zero over the complete JPEG byte sequence. Sender code can
use:

```cpp
uint32_t checksum = UdpFrameSender::crc32(data, length);
```

A receiver must assemble every payload in index order in memory, then compute
the same CRC across exactly `frameSize` bytes. A CRC mismatch invalidates the
entire frame.

## Receiver algorithm

For each sender address and frame ID:

1. Require at least 32 datagram bytes.
2. Decode the fixed header as little-endian.
3. Require the `NIUS` magic, version 1, and header size 32.
4. Require `payloadSize <= 1200` and datagram length equal to
   `headerSize + payloadSize`.
5. Require `chunkCount > 0` and `chunkIndex < chunkCount`.
6. Require `frameSize > 0` and ensure allocation remains below the receiver's
   configured maximum JPEG size.
7. Verify that the chunk offset and payload do not exceed `frameSize`.
8. For every packet with the same frame ID, require identical `timestampMs`,
   `frameSize`, `frameCrc32`, and `chunkCount`.
9. Copy a new chunk to `chunkIndex * 1200` and record its receipt. Ignore an
   exact duplicate; reject inconsistent duplicate metadata or content.
10. Complete only when all indexes from zero through `chunkCount - 1` exist.
11. Verify CRC32, then validate/decode the JPEG.
12. Expire incomplete old frames with a bounded timeout or when a newer-frame
   policy evicts them.

Receiving the packet marked final does **not** imply that earlier UDP datagrams
arrived.

## Validation relationships

A receiver should also enforce:

```text
chunkCount = ceil(frameSize / 1200)
payloadSize = min(1200, frameSize - chunkIndex * 1200)
final flag = (chunkIndex + 1 == chunkCount)
```

Rejecting inconsistent relationships prevents malformed packets from creating
holes, overlaps, or out-of-bounds writes.

## Frame identifiers and wraparound

The sender increments a 32-bit `frameId` once per attempted frame, starting at
one after startup. The identifier eventually wraps. Receivers should compare IDs
with modular arithmetic or treat a changed sender endpoint/restart as a new
session rather than assuming IDs increase forever.

`timestampMs` is also a wrapping 32-bit sender uptime value. It is useful for
relative latency and consistency checks, not as a wall-clock timestamp.

## Loss and eviction policy

UDP v1 has no retransmission. A low-latency receiver commonly keeps only a small
number of active frame assemblies and evicts an incomplete older frame after a
newer frame begins. A recording receiver may retain several frames for a short
deadline, but memory use must remain bounded.

Track these counters separately:

- Complete frames received
- Incomplete frames expired or evicted
- CRC failures
- Malformed/inconsistent packets
- Duplicate packets
- JPEG decode failures after a valid CRC

This separation distinguishes network loss from corruption or receiver bugs.

## Sender behavior

`UdpFrameSender`:

- Accepts JPEG frames only
- Uses payloads no larger than 1200 bytes
- Computes one complete-frame CRC32
- Assigns one ID and timestamp to all chunks of a frame
- Sends chunks in increasing index order
- Retries a local datagram enqueue up to five times with short exponential
  backoff
- Optionally waits `packetIntervalUs` between datagrams
- Returns after the complete frame is queued or a bounded local send failure

It does not know whether the receiver received or displayed a frame.

## Transport and security limits

The protocol provides no:

- Delivery guarantee or retransmission
- Congestion control or automatic bitrate adaptation
- Receiver acknowledgement
- Confidentiality
- Authentication or source verification
- Replay protection
- Fragment recovery across protocol versions

Use it on a controlled network or add an appropriate secure tunnel/application
layer. When reliable ordered delivery matters more than frame freshness, use
NiusCam's HTTP/MJPEG path instead.

See [Streaming](STREAMING.md) for sender setup and transport selection, and
[Verified results](VERIFIED.md) for reproduced measurements.
