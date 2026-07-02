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
| XIAO ESP32-S3 Sense | OV2640, 160-degree lens, seller-declared 650 nm IR-cut filter | Sensor PID `0x26`; checksum-valid 1600 x 1200 JPEG decoded; visibly wide/fisheye field of view; optical cutoff not verified |
| AI-Thinker ESP32-CAM | OV2640, 160-degree lens, seller-declared visible + 850 nm dual-pass filter | Sensor PID `0x26`; checksum-valid 1600 x 1200 JPEG decoded; visibly wide field of view and low-light color response; 850 nm passband not verified |
| ESP32-S3-CAM N16R8 | OV5640 fixed-focus, 130-degree lens | Sensor PID `0x5640`; exact profile produced a checksum-valid, focused 2560 x 1920 scene JPEG after mechanical lens adjustment; 649,692-byte staged sample; optional direct DMA verified separately |
| AI-Thinker ESP32-CAM | OV5640 fixed-focus, 65-degree lens | Sensor PID `0x5640`; exact profile produced a checksum-valid 2560 x 1920 JPEG; 503,128-byte sample; sharp output |
| ESP32-S3-CAM N16R8 | `DC-5640` AF, 50 mm flex | Sensor PID `0x5640` detected over SCCB; seller pinout confirms two-lane MIPI CSI-2, which is incompatible with the ESP32 DVP port; no capture or physical-AF claim |

The OV2640 screenshots verify capture and the declared wide-angle character.
They do not spectrally prove either filter. The AI-Thinker module was
also tested in a room lit only by PC monitors using OmniVision's documented
automatic low-light frame-rate timing. It produced usable color output; no
grayscale effect was applied. The camera module contains no active IR emitter;
true dark-scene imaging requires a separate 850 nm illuminator. Its optical
passband and illuminated range remain unverified without controlled IR sources
and spectral equipment.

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

### OV5640 module interface result

Two fixed-focus DVP replacements identified as PID `0x5640` and produced
checksum-valid, OpenCV-decoded 2560 x 1920 JPEGs. The focused ESP32-S3-CAM
130-degree sample measured 649,692 bytes; the AI-Thinker 65-degree sample
measured 503,128 bytes. Both contained recognizable scene detail. File size and
sharpness remain scene-dependent; lens angles are module declarations rather
than calibrated geometric measurements.

NiusCam 0.2.0 provides explicit direct DMA with the verified constraints:
QSXGA JPEG, JPEG quality 16 or higher, at least two Latest-mode PSRAM buffers,
20 MHz XCLK, ESP32-S3, and Arduino-ESP32 3.3 or newer. Activation validates a
frame and teardown restores staged mode.

With those constraints, 20 consecutive direct-DMA QSXGA frames succeeded with
no capture failure; the transmitted sample passed FNV-1a validation, decoded
at 2560 x 1920, and contained a recognizable scene. A staged-DMA QSXGA run
immediately after direct-mode teardown also completed 20 of 20 captures and
decoded successfully, verifying lifecycle isolation. Direct mode removes the
staged CPU copy but is not claimed to increase delivered FPS. Other OV5640
resolutions use the staged path.

The ESP32-S3 module's internal QSXGA color-bar pattern was also captured and
decoded. Its vertical bars have sharp boundaries and the expected white,
yellow, cyan, green, magenta, red, blue, and black ordering. This verifies the
digital test-pattern, DVP, channel-order, and JPEG-transport path. It does not
validate the sensor's natural pixel-array output or optics.

### Incompatible DC-5640 autofocus module

The installed module identifies as OV5640 over SCCB and accepts the AF firmware
and commands, returning status `0x10`. The seller drawing for the flex marked
`DC-5640`, however, assigns pins 12/14 to `MDP1/MDN1`, pins 16/18 to
`MCP/MCN`, and pins 20/22 to `MDP0/MDN0`; pins needed for the parallel DVP bus
are absent. This is a two-lane MIPI CSI-2 module connected to a DVP-only ESP32
camera port.

That physical interface mismatch explains why identity reads work while JPEG
and RGB565 capture do not. Reprogramming OV5640 output-mode registers cannot
create parallel signals on flex contacts that are physically routed as MIPI
differential lanes. The seller pinout also shows a dedicated AF supply contact,
while the published OV2640 baseboard schematic leaves the corresponding extra
contacts unpowered.

No image, FPS, image-quality result, or physical lens movement is claimed for
the `DC-5640`. AF status verifies the sensor's command state only. A future
hardware verification requires an explicitly DVP-wired OV5640 AF module whose
voltage rails and actuator supply match the baseboard or a suitable adapter.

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

No current or wattage claim is made. Eco uses a 10 MHz XCLK and one WhenEmpty buffer. Balanced uses a 20 MHz XCLK and two Latest buffers. Turbo uses a 20 MHz XCLK and three Latest buffers. All three standard profiles use staged DMA; optional direct mode is selected explicitly. The library also verifies camera driver deinitialization, hardware PWDN where wired, explicit application-controlled Wi-Fi sleep policy, and successful camera restoration. No reset, sustained heap decline, or thermal fault appeared in the one-hour runs. Measure complete-device current externally for a specific design.
