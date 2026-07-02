# Supported hardware

NiusCam separates **board wiring** from **sensor capability**. A board profile
describes GPIO and storage connections; the detected sensor model determines
which resolutions, formats, controls, and DMA paths are allowed.

## Verified camera modules

| Module | Arduino board selection | Sensor | Camera resolution | Storage | Verification |
| --- | --- | --- | ---: | --- | --- |
| ESP32-S3-CAM N16R8 | ESP32S3 Dev Module | OV2640, 66-degree | Up to 1600 x 1200 | SD_MMC 1-bit | Camera, controls, storage, recovery, and endurance |
| ESP32-S3-CAM N16R8 | ESP32S3 Dev Module | OV5640 AF, 50 mm flex | Up to 2592 x 1944 | SD_MMC 1-bit | Identity, configuration, and autofocus verified; installed module frame bus did not operate |
| AI-Thinker ESP32-CAM | AI Thinker ESP32-CAM | OV2640, 160-degree, 850 nm IR/night vision | Up to 1600 x 1200 | SD_MMC 1-bit | Capture, decode, and wide field of view verified |
| Seeed Studio XIAO ESP32-S3 Sense | XIAO_ESP32S3 | OV3660, 66-degree | Up to 2048 x 1536 | SPI microSD | Camera, controls, storage, recovery, and endurance |
| Seeed Studio XIAO ESP32-S3 Sense | XIAO_ESP32S3 | OV2640, 160-degree, 650 nm IR | Up to 1600 x 1200 | SPI microSD | Capture, decode, and wide field of view verified |

The exact reproduced measurements are in [Verified results](VERIFIED.md).

## Camera sensors

### OV2640

- Hardware verified on both ESP32-S3-CAM N16R8 and AI-Thinker ESP32-CAM
- Native maximum: 1600 x 1200
- Capability paths: JPEG, grayscale, RGB565, YUV422, and RGB888
- RAW is not exposed by the bundled sensor driver
- Sharpness and denoise operations are not provided by the bundled OV2640
  sensor implementation; NiusCam reports them as unsupported
- PSRAM DMA is available on a compatible ESP32-S3 path and ignored on the
  original ESP32

### OV3660

- Hardware verified on XIAO ESP32-S3 Sense
- Native maximum: 2048 x 1536
- JPEG and grayscale supported from QQVGA through QXGA
- RGB-family modes are restricted to combinations verified as stable by the
  capability table
- Sharpness and denoise controls are available
- PSRAM DMA requests are deliberately vetoed for the verified OV3660 path

### OV5640

- Sensor identity, capability metadata, and autofocus are implemented
- Native maximum represented by the library: 2592 x 1944
- JPEG, grayscale, and RGB-family capability paths are represented
- The installed module was detected as PID `0x5640` and completed a single-shot
  autofocus operation with focused status `0x10`
- The same module produced no VSYNC, HREF, or PCLK transitions in JPEG or
  RGB565 tests, so captured-image operation is not verified

OV5640 driver and autofocus support do not imply that an arbitrary replacement
module is electrically interchangeable. SCCB register access can work even
when the module's DVP frame bus, actuator supply, pinout, or connector is
incompatible. See [OV5640 autofocus](AUTOFOCUS.md).

## Lens and imaging-module variants

The following changes normally keep the same sensor driver:

- Wider or narrower field-of-view lens
- Different focal length
- Manual-focus or fixed-focus lens assembly
- IR-cut or no-IR filter
- External IR illumination or night-vision assembly

They affect optics and image tuning, not the digital camera protocol. A module
still needs the same sensor, voltage requirements, pin mapping, clocking, and
connector orientation. Autofocus actuators, motorized filters, flash LEDs, and
extra illumination controls may require additional power or GPIO. NiusCam
supports the OV5640 internal autofocus command path; it does not automatically
control a module's IR LEDs or mechanical IR-cut filter.

`CameraModuleInfo` records a module's declared lens angle, IR wavelength, flex
cable length, autofocus, and night-vision properties. These are descriptive
metadata, not sensor settings. A screenshot can demonstrate a wide field of
view and visible IR response, but it cannot prove that an optical filter is
exactly 650 nm or 850 nm. NiusCam exposes the OV2640 manufacturer's documented
automatic low-light frame-rate timing without forcing grayscale; see
[OV2640 low-light timing](OV2640_LOW_LIGHT.md). Active IR illumination still
requires a powered emitter or module-specific control circuit.

## Automatic board selection

For the verified Arduino board targets, this is enough:

```cpp
Camera camera;
Result result = camera.begin();
```

The default mapping is compile-time based:

| Compiled target | Selected NiusCam profile |
| --- | --- |
| `XIAO_ESP32S3` | Seeed Studio XIAO ESP32-S3 Sense |
| Original ESP32 | AI-Thinker ESP32-CAM |
| Other ESP32-S3 | ESP32-S3-CAM N16R8 |

This mapping cannot inspect a board name electrically. If a project uses a
generic target with different wiring, pass a specific built-in profile or a
custom profile.

Generic board methods auto-detect the supported sensor. Exact methods enforce
both the board wiring and expected sensor while exposing optical metadata:

| Method | Module description |
| --- | --- |
| `Esp32S3CamOv2640Standard()` | OV2640, 66-degree lens |
| `Esp32S3CamOv5640Autofocus50mm()` | OV5640 AF, 50 mm flex |
| `AiThinkerEsp32CamOv2640Wide850nm()` | OV2640, 160-degree lens, 850 nm IR/night vision |
| `XiaoEsp32S3SenseOv3660Standard()` | OV3660, 66-degree lens |
| `XiaoEsp32S3SenseOv2640Wide650nm()` | OV2640, 160-degree lens, 650 nm IR |

## Explicit built-in profile

Most applications should use the automatic selection. An explicit profile is
useful when compiling a generic board definition:

```cpp
Camera camera;
Config config;
config.useBalanced();

const BoardProfile &board = BoardProfiles::XiaoEsp32S3Sense();
Result result = camera.begin(board, config);
```

The extra scope operator appears only in this uncommon profile-selection path;
normal capture and control use object methods.

## Custom camera module

Create a `BoardProfile` with the camera bus, storage bus, and expected sensor:

```cpp
const BoardProfile customBoard = {
    "My ESP32-S3 camera",
    {// pwdn, reset, xclk, sda, scl
     -1, -1, 15, 4, 5,
     // d7, d6, d5, d4, d3, d2, d1, d0
     16, 17, 18, 12, 10, 8, 9, 11,
     // vsync, href, pclk
     6, 7, 13},
    {// bus, clk, MOSI/CMD, MISO/D0, CS
     StorageBus::None, -1, -1, -1, -1},
    SensorModel::OV2640,
    false};

Camera camera;
Result result = camera.begin(customBoard);
```

Set `expectedSensor` to the actual sensor model so NiusCam can reject a wrong
or misidentified module safely. Use `SensorModel::Unknown` only when deliberately
developing an unrecognized sensor path. The `verifiedCandidate` field is
metadata; it does not turn untested hardware into a verified configuration.

## Storage wiring

Built-in storage is selected with the same board profile:

| Module | Bus | Public behavior |
| --- | --- | --- |
| ESP32-S3-CAM N16R8 | SD_MMC, 1-bit | Uses a reduced pin set to avoid common camera conflicts |
| AI-Thinker ESP32-CAM | SD_MMC, 1-bit | Uses a reduced pin set to avoid common camera/flash conflicts |
| XIAO ESP32-S3 Sense | SPI | Uses the Sense expansion board's microSD interface |

For XIAO ESP32-S3 Sense, the expansion board must be fully seated and its SD/SPI
bridge must be connected as specified by Seeed's
[filesystem guide](https://wiki.seeedstudio.com/xiao_esp32s3_sense_filesystem/).
See [Storage](STORAGE.md) for media preparation and diagnostics.

## Electrical boundaries

NiusCam cannot compensate for:

- An incompatible FPC connector or reversed ribbon cable
- Incorrect I/O voltage or missing sensor power rail
- A module that uses MIPI CSI rather than the ESP32 parallel camera interface
- Different GPIO wiring without a matching profile
- Insufficient power during camera, microSD, or Wi-Fi peaks
- A sensor driver absent from the bundled Espressif camera component

Confirm a module's schematic and sensor part number before assuming software
compatibility.
