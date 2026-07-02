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
| Compile matrix | 8 public examples x 3 board targets x Arduino-ESP32 3.0.7 and 3.3.10 | 48 / 48 passed |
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

## Replacement optical modules

Focused replacement-module checks were performed without repeating endurance
or comparative benchmarks:

| Board | Declared module | Reproduced result |
| --- | --- | --- |
| XIAO ESP32-S3 Sense | OV2640, 160-degree lens, 650 nm IR | Sensor PID `0x26`; checksum-valid 1600 x 1200 JPEG decoded; visibly wide/fisheye field of view and visible IR response |
| AI-Thinker ESP32-CAM | OV2640, 160-degree lens, 850 nm IR/night vision | Sensor PID `0x26`; checksum-valid 1600 x 1200 JPEG decoded; visibly wide field of view and IR-sensitive color response |
| ESP32-S3-CAM N16R8 | OV5640 AF, 50 mm flex | Sensor PID `0x5640`; autofocus firmware and 5/5 focus cycles passed; JPEG and RGB565 capture failed because VSYNC, HREF, and PCLK did not reach the expected board inputs |

The OV2640 screenshots verify capture and the declared wide-angle character.
They do not spectrally prove 650 nm or 850 nm filters. The AI-Thinker module was
also tested in a room lit only by PC monitors using OmniVision's documented
automatic low-light frame-rate timing. It produced usable color output; no
grayscale effect was applied. A separate active IR illuminator was not observed,
so 850 nm illumination power and range remain unverified.

### AI-Thinker OV2640 dark-scene measurements

The module used a 24 MHz XCLK, JPEG quality 12, and the documented 60 Hz
automatic frame-rate sequence. Each row covers 80 consecutive successful
captures followed by one checksum-validated, decoded sample.

| Resolution | Delivered FPS | Mean JPEG bytes | Mean luma | Laplacian sharpness | Failures |
| --- | ---: | ---: | ---: | ---: | ---: |
| 320 x 240 | 7.50 | 8,429 | 102.97 | 589.79 | 0 / 80 |
| 640 x 480 | 3.75 | 21,432 | 110.44 | 209.96 | 0 / 80 |
| 800 x 600 | 3.75 | 32,402 | 111.14 | 199.16 | 0 / 80 |
| 1024 x 768 | 1.87 | 45,470 | 101.88 | 106.85 | 0 / 80 |
| 1280 x 1024 | 1.87 | 73,077 | 100.41 | 67.93 | 0 / 80 |
| 1600 x 1200 | 1.87 | 110,606 | 101.38 | 63.06 | 0 / 80 |

Sharpness values are scene- and resolution-dependent and should not be compared
as a normalized optical score. The result demonstrates the expected tradeoff:
longer low-light exposure raises usable brightness by reducing delivered FPS.

### XIAO OV2640 dark-scene measurements

With its normal 20 MHz timing and no low-light frame-rate sequence, the XIAO
replacement delivered 25.01 FPS at VGA/SVGA and 12.51 FPS from XGA through
UXGA, with zero failures in 400 measured captures. Decoded mean luma remained
about 21-25, confirming that high throughput alone did not provide comparable
dark-scene exposure.

### OV5640 autofocus and frame interface

Five single-shot autofocus cycles completed with focused status `0x10`. Mean
latency was 3.095 seconds, with a 2.975-3.191 second range. Image FPS and quality
cannot be measured because no frame reaches the ESP32.

The sensor was explicitly placed in DVP mode, its DVP/VFIFO clocks and output
pads were enabled, and its data pins toggled. Commanding VSYNC, HREF, and PCLK
pads low and high through the OV5640's documented pad-test registers did not
change the board's corresponding GPIO inputs. This isolates the failure to the
module/connector routing or contact path; changing the ESP32 capture HAL cannot
reconstruct absent synchronization signals. No OV5640 screenshot is claimed.

The `PinDiscovery` example later made this per-line conclusive. It drives each
OV5640 pad one at a time in SCCB-commanded GPIO mode and scans every safe
ESP32-S3 GPIO (not only the expected inputs) for a pin that follows. On this
module, six sensor data pads arrive exactly where the board profile expects
them - D9 to GPIO16, D8 to GPIO17, D7 to GPIO18, D6 to GPIO12, D5 to GPIO10,
and D4 to GPIO8 - and stream real edge activity in function mode, while five
pads never reach any ESP32 GPIO at all: VSYNC, HREF, PCLK, D3, and D2. A
shifted or alternative pin mapping is therefore ruled out; a contiguous
contact group in the module or connector path is electrically open. Parallel
DVP capture cannot work without PCLK, VSYNC, and HREF, so capture on this
specific module is a hardware fault, not a configuration or driver issue.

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
