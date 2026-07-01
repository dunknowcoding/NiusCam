# Verified results

These results were reproduced on physical hardware with Arduino-ESP32 3.3.10. They are observations, not guarantees for every module, lens, power supply, card, or radio environment.

All bundled examples compile with Arduino-ESP32 3.0.7 and 3.3.10. Hardware results below use 3.3.10.

This page intentionally reports only reproducible outcomes. Development ports,
card brands, private network configuration, raw captures, and diagnostic logs
are not part of the public library documentation.

## Validation scope

| Gate | Coverage | Outcome |
| --- | --- | --- |
| Arduino library structure | Release archive, strict Arduino lint and Library Manager submission rules | No errors or warnings |
| Compile matrix | 6 public examples x 3 board targets x Arduino-ESP32 3.0.7 and 3.3.10 | 36 / 36 passed |
| Sensor identity and controls | OV2640 on two boards; OV3660 on XIAO Sense | Correct identity; supported controls passed |
| Format and frame-size capability | JPEG, grayscale, RGB565, YUV422, RGB888 where represented as supported | Supported combinations captured; unsupported combinations rejected |
| Storage integrity | Mount, deterministic write/flush, unmount/remount, checksum readback, capacity/free-space query, sequential JPEG validation | Passed on all three boards |
| Endurance and recovery | One-hour capture per board plus lifecycle recovery | Passed without corruption, reset, or sustained memory decline |
| Optional transports | HTTP snapshot, MJPEG, and UDP on the same local link | Completed with reconnect and decoded-frame checks |
| Image equivalence | Direct bundled driver versus NiusCam at identical settings | No re-encoding; measurements remained closely aligned |

The full user-facing setup and compatibility boundaries are documented in
[Getting started](GETTING_STARTED.md), [Supported hardware](HARDWARE.md), and
[Configuration](CONFIGURATION.md).

## Camera and storage endurance

| Board | Sensor | Duration | Valid JPEG frames | Capture/corruption failures | Atomic SD writes | Recovery |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| ESP32-S3-CAM N16R8 | OV2640 | 1 hour | 89,890 | 0 / 0 | 60 / 60 | Pass |
| AI-Thinker ESP32-CAM | OV2640 | 1 hour | 90,028 | 0 / 0 | 60 / 60 | Pass |
| Seeed Studio XIAO ESP32-S3 Sense | OV3660 | 1 hour | 90,802 | 0 / 0 | 10 / 10 separate | Pass |

Heap and PSRAM remained flat during all three sustained runs. The ESP32-CAM also completed 50 rapid deinitialize/reinitialize cycles and 500 captures with no exposed failure after bounded PWDN recovery was enabled.

On all three boards, a separate media-integrity pass wrote and flushed a deterministic 1 MiB file, unmounted and remounted the card, read the complete file back with the same checksum, reported capacity/free space, and validated the start/end markers of ten sequential JPEG files. All stages passed. Transfer rates are intentionally not published because card models vary widely. The XIAO's ten writes were performed after its camera-only endurance interval.

Both OV2640 boards captured all 70 tested JPEG, grayscale, RGB565, YUV422, and RGB888 frame-size combinations through the sensor's native 1600 x 1200 limit. High-resolution uncompressed capture on ESP32-S3 required PSRAM DMA. RAW mode was rejected by the bundled sensor driver. Twenty-six portable sensor controls passed; OV2640 reports sharpness and denoise as unsupported.

The XIAO ESP32-S3 Sense detected OV3660 correctly and passed all 28 tested sensor controls. JPEG and grayscale captured from 160 x 120 through 2048 x 1536. Stable RGB565, YUV422, and RGB888 modes are encoded in the capability table; unsupported combinations are rejected before driver startup. Turbo delivered 26.88 FPS at VGA with zero capture failures while sensor capability logic safely vetoed PSRAM DMA. Its SPI storage passed the separate integrity/remount sequence described above.

## Driver overhead and throughput

At identical VGA JPEG Turbo settings on ESP32-S3-CAM, direct `esp_camera` and NiusCam each delivered 24.72 FPS with zero failures. The NiusCam core facade added 2,948 bytes of flash and 24 bytes of persistent RAM in this comparison.

The tuned Turbo profile delivered 24.72 FPS versus 12.43 FPS for a conservative one-buffer, capture-when-empty baseline. This difference comes from profile configuration, not image processing or a replacement sensor HAL.

## Network transport

On one 30-second VGA JPEG run over the same local link with the final TCP no-delay path:

| Transport | Delivered FPS | Reconnect median / p95 | Notes |
| --- | ---: | ---: | --- |
| UDP v1 | 24.67 | 16 / 94 ms | 740 complete frames, 4 incomplete frames dropped, 0 CRC failures; 10/10 reconnects |
| HTTP MJPEG | 15.53 | 132.5 / 203 ms | 466 complete frames; 10/10 reconnects |
| HTTP snapshot | n/a | n/a | 20 requests, 173.5 ms mean and 313 ms maximum latency |

UDP, snapshots, and MJPEG carry the same camera-produced JPEG bytes without re-encoding. Private decoded-frame checks found no corrupt complete frame. Transport samples had comparable luminance and sharpness; changing exposure during the initial UDP settling period accounted for its larger temporal luminance variation. Ten combined capture/send attempts were unavailable during the UDP interval, but Latest mode still delivered 740 complete frames; results vary with radio and scene conditions.

## Image-quality equivalence

A separate static-scene comparison used identical VGA JPEG settings, 80 warm-up frames, then 20 decoded samples from direct `esp_camera` and 20 from NiusCam. Mean JPEG size differed by 0.10%, mean luminance by 0.24%, and mean Laplacian sharpness by 1.15%. Centered temporal luminance noise was 1.04 direct and 1.09 through NiusCam. Both paths decoded every frame, had no white clipping, and had under 0.001% black clipping. Small channel differences followed sequential sensor reinitialization and automatic white-balance settling; NiusCam performs no image re-encoding or pixel processing.

## Power claims

No current or wattage claim is made. Eco uses a 10 MHz XCLK, one WhenEmpty buffer, and no PSRAM DMA request. Balanced uses a 20 MHz XCLK and two Latest buffers. Turbo uses a 20 MHz XCLK, three Latest buffers, and capability-gated PSRAM DMA. The library also verifies camera driver deinitialization, hardware PWDN where wired, explicit application-controlled Wi-Fi sleep policy, and successful camera restoration. No reset, sustained heap decline, or thermal fault appeared in the one-hour runs. Measure complete-device current externally for a specific design.
