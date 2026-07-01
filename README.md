# NiusCam

NiusCam is a lean Arduino camera library for ESP32 boards. It adds typed configuration, safe frame ownership, board profiles, complete sensor access, SD storage, HTTP MJPEG, and a low-latency UDP transport on top of the camera driver bundled with Arduino-ESP32.

## Installation

1. Install **esp32 by Espressif Systems 3.x** from the Arduino Boards Manager.
2. Install the NiusCam release ZIP with **Sketch > Include Library > Add .ZIP Library**, or place the `NiusCam` directory in the Arduino sketchbook's `libraries` directory.
3. Select the matching ESP32 board. Enable PSRAM for ESP32-S3 targets, then open a NiusCam example from **File > Examples > NiusCam**.

No separate camera-driver package is required. NiusCam uses the `esp32-camera` component bundled with Arduino-ESP32.

## Supported hardware

| Board profile | Sensor | Storage | Status |
| --- | --- | --- | --- |
| ESP32-S3-CAM N16R8 | OV2640 | SD_MMC, 1-bit | Camera and storage verified |
| AI-Thinker ESP32-CAM | OV2640 | SD_MMC, 1-bit | Camera and storage verified |
| Seeed Studio XIAO ESP32-S3 Sense | OV3660 | SPI SD | Camera and storage verified |

OV5640 is recognized by the capability layer but is not yet hardware-verified. Lens angle, focal length, and IR-filter changes do not require a new sensor driver when the electrical interface and sensor model remain unchanged.

## Requirements

- Arduino-ESP32 3.x
- PSRAM enabled for resolutions above CIF and for multiple frame buffers
- A JPEG pixel format for HTTP or UDP streaming

## Quick start

```cpp
#include <NiusCam.h>

using namespace NiusCam;

Camera camera;

void setup() {
  Serial.begin(115200);
  Result result = camera.begin();
  if (!result) Serial.println(result.message());
}

void loop() {
  Frame frame = camera.capture();
  if (frame) Serial.printf("%u bytes\n", frame.size());
}
```

`Frame` is move-only and returns the Espressif frame buffer automatically at the end of its scope. Release it before long waits or another subsystem that needs PSRAM.

## Profiles

- `Eco`: one buffer, QVGA, 10 MHz XCLK, conservative resource use.
- `Balanced`: two latest-frame buffers, VGA, and conservative PSRAM DMA defaults.
- `Turbo`: three latest-frame buffers and throughput-oriented JPEG defaults.
- `Custom`: start from any profile and edit every `Config` field.

Profiles are starting points, not universal performance claims. Results depend on sensor, lighting, radio conditions, Arduino-ESP32 version, and power supply.

The examples favor object-style setup:

```cpp
Config config;
config.useTurbo();
config.jpegQuality = 12;
camera.begin(config);
```

## Optional modules

Include only what a sketch uses:

- `<NiusCamStorage.h>` for atomic JPEG saves and bounded sequences.
- `<NiusCamHttp.h>` for `/snapshot.jpg` and `/stream` endpoints.
- `<NiusCamUdp.h>` for packetized low-latency JPEG delivery.

The Arduino linker removes unused modules from the final firmware. See the bundled examples and [API guide](docs/API.md).

Reproduced hardware measurements are listed in [Verified results](docs/VERIFIED.md).

## Safety and troubleshooting

- Select a board profile whose camera wiring matches the physical board. A wrong profile normally reports that the camera was not found.
- NiusCam rejects a detected sensor that differs from the profile unless `config.validateSensor` is set to `false`.
- Use a stable 5 V supply for ESP32-CAM boards. Brownouts commonly resemble camera or SD failures.
- SD_MMC profiles use one-bit mode to reduce pin conflicts and startup risk.
- Prepare camera media as FAT32 and safely eject it before insertion. The XIAO ESP32-S3 Sense is [specified by Seeed for cards up to 32 GB](https://wiki.seeedstudio.com/xiao_esp32s3_sense_filesystem/); its Sense expansion board must be fully seated and its J3 SD/SPI bridge must be connected.
- An SD `GO_IDLE_STATE` or `CMD0` failure occurs before filesystem mounting. Check card insertion, the expansion-board connection, J3, and card power cycling; reformatting cannot repair a card that does not answer the SPI reset command.
- If camera startup reports `camera not found`, verify the selected Arduino board and camera ribbon orientation before changing pin definitions.
- If high-resolution capture fails, enable PSRAM and start with `Balanced`; uncompressed formats consume much more memory than JPEG.
- UDP is intentionally best-effort. Receivers must discard incomplete frames and validate CRC32.

## License

NiusCam is licensed under Apache-2.0. It uses, but does not vendor, Espressif's Apache-2.0 `esp32-camera` component supplied by Arduino-ESP32. See [NOTICE](NOTICE).
