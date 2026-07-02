# Supported hardware

NiusCam separates **board wiring** from **sensor capability**. A board profile
describes GPIO and storage connections; the detected sensor model determines
which resolutions, formats, controls, and DMA paths are allowed.

## Verified camera modules

| Module | Arduino board selection | Sensor | Camera resolution | Storage | Verification |
| --- | --- | --- | ---: | --- | --- |
| ESP32-S3-CAM N16R8 | ESP32S3 Dev Module | OV2640, 66-degree | Up to 1600 x 1200 | SD_MMC 1-bit | Camera, controls, storage, recovery, and endurance |
| ESP32-S3-CAM N16R8 | ESP32S3 Dev Module | OV5640 fixed-focus, 130-degree | Sensor array 2592 x 1944; verified JPEG 2560 x 1920 | SD_MMC 1-bit | Sensor identity, focused full-resolution capture/decode, staged DMA, and optional direct-PSRAM DMA |
| AI-Thinker ESP32-CAM | AI Thinker ESP32-CAM | OV2640, 160-degree, seller-declared visible + 850 nm dual-pass filter | Up to 1600 x 1200 | SD_MMC 1-bit | Capture, decode, and wide field of view verified; passband unverified |
| AI-Thinker ESP32-CAM | AI Thinker ESP32-CAM | OV5640 fixed-focus, 65-degree | Sensor array 2592 x 1944; verified JPEG 2560 x 1920 | SD_MMC 1-bit | Sensor identity and sharp full-resolution JPEG capture/decode |
| Seeed Studio XIAO ESP32-S3 Sense | XIAO_ESP32S3 | OV3660, 66-degree | Up to 2048 x 1536 | SPI microSD | Camera, controls, storage, recovery, and endurance |
| Seeed Studio XIAO ESP32-S3 Sense | XIAO_ESP32S3 | OV2640, 160-degree, seller-declared 650 nm IR-cut filter | Up to 1600 x 1200 | SPI microSD | Capture, decode, and wide field of view verified; cutoff unverified |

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

- Sensor identity, capability metadata, fixed-focus capture, and optional
  autofocus control are implemented
- Native sensor array: 2592 x 1944; the bundled driver's QSXGA mode delivers
  2560 x 1920 JPEGs
- JPEG, grayscale, and RGB-family capability paths are represented
- A DVP-wired module with compatible voltage rails and actuator power is
  required; a 24-pin connector does not establish interface compatibility
- Fixed-focus DVP modules were captured at 2560 x 1920 on ESP32-S3-CAM and
  AI-Thinker ESP32-CAM
- Staged DMA remains the default and supports the complete verified resolution
  range
- Optional direct-to-PSRAM DMA is verified for QSXGA JPEG on ESP32-S3 with two
  or more Latest-mode buffers, JPEG quality 16 or higher, and 20 MHz XCLK. Use
  `config.useDirectDma()` to apply the dependent settings. VGA and other OV5640
  sizes remain on staged DMA
- The installed `DC-5640` flex was identified over SCCB, but the seller's
  drawing shows a two-lane MIPI CSI-2 pinout, so it is not supported by the
  ESP32-S3 parallel camera peripheral

OV5640 driver and autofocus support do not imply that an arbitrary replacement
module is electrically interchangeable. SCCB register access can work even
when the module's DVP frame bus, actuator supply, pinout, or connector is
incompatible. See [OV5640 autofocus](AUTOFOCUS.md).

The `DC-5640` seller drawing assigns MIPI data lane 1 to pins 12/14, the MIPI
clock lane to pins 16/18, and MIPI data lane 0 to pins 20/22. A compatible DVP
module instead needs pixel data and PCLK on those connector positions. No
software register sequence or alternate ESP32 GPIO map can convert those
physical differential lanes into the missing parallel bus.

#### Supported 24-pin OV5640 DVP layout

OV5640 vendors reuse the same sensor and 24-pin connector for electrically
different modules. Before insertion, obtain the pin table for the exact flex
revision and compare every row below. Do not infer compatibility from
`OV5640`, `AF`, cable length, connector pitch, or a storefront title.

| Flex pin | Required DVP function | ESP32-S3-CAM connection |
| ---: | --- | --- |
| 1 | STROBE or NC (unused) | NC |
| 2 | AGND | GND |
| 3 | SDA / SIO_D | GPIO4 |
| 4 | AVDD | Published baseboard: 2.8 V |
| 5 | SCL / SIO_C | GPIO5 |
| 6 | RESET | Held high on the published baseboard |
| 7 | VSYNC | GPIO6 |
| 8 | PWDN | Held low on the published baseboard |
| 9 | HREF / HSYNC | GPIO7 |
| 10 | DVDD | Published baseboard: 1.2 V; verify the module requirement |
| 11 | DOVDD | Published baseboard: 3.3 V; verify the module rating |
| 12 | D9 | GPIO16 (ESP data bit 7) |
| 13 | XCLK / MCLK | GPIO15 |
| 14 | D8 | GPIO17 (ESP data bit 6) |
| 15 | DGND | GND |
| 16 | D7 | GPIO18 (ESP data bit 5) |
| 17 | PCLK | GPIO13 |
| 18 | D6 | GPIO12 (ESP data bit 4) |
| 19 | D2 | GPIO11 (ESP data bit 0) |
| 20 | D5 | GPIO10 (ESP data bit 3) |
| 21 | D3 | GPIO9 (ESP data bit 1) |
| 22 | D4 | GPIO8 (ESP data bit 2) |
| 23 | AF-VDD for an AF module | NC on the published baseboard |
| 24 | AF-GND/GND when required by the module | NC on the published baseboard |

The table defines the DVP signal layout supported by the NiusCam S3 profile;
it does not certify the published OV2640 baseboard's power rails for an
arbitrary bare OV5640 flex. The commonly documented OV5640 module layout uses
about 1.5 V DVDD and a separate AF supply, while this baseboard schematic shows
1.2 V on pin 10 and no connection on pins 23/24. Use a correctly regulated
adapter/baseboard unless the exact module datasheet explicitly permits the
available rails. Never bridge an unknown flex pin directly to a supply.

Reject the module for this profile if its table contains MIPI names such as
`MDP`, `MDN`, `MCP`, or `MCN`, omits `PCLK`, or does not provide all eight DVP
bits D2-D9. A custom `BoardProfile` can remap DVP GPIOs, but it cannot add a
MIPI receiver or correct voltage rails.

#### Can NiusCam drive a DC-5640?

Not as a complete camera on ESP32-S3. NiusCam can communicate with its OV5640
control interface over SCCB and can implement sensor and autofocus register
sequences, but the ESP32-S3 camera controller receives parallel DVP. The
`DC-5640` flex exposes two-lane MIPI CSI-2 instead. MIPI uses a D-PHY electrical
layer and high-speed packet protocol; it cannot be sampled reliably by GPIO,
I2S, SPI, or a replacement software capture loop.

A complete `DC-5640` backend is feasible only with one of these hardware paths:

- a carrier with a MIPI CSI-2 receiver and a regulated connector matching the
  exact flex revision, such as an ESP32-P4 design;
- an external MIPI CSI-2-to-parallel-DVP bridge plus the required module power
  rails, after which the existing NiusCam DVP capture backend can receive the
  converted stream; or
- a different, explicitly DVP-wired OV5640 module for the present ESP32-S3-CAM.

The first path requires a separate CSI capture backend rather than a pin-profile
addition. The second requires bridge initialization and cannot be implemented
for the current unmodified baseboard in firmware alone. NiusCam will not expose
a `DC-5640` ESP32-S3 profile that can detect the sensor but can never capture a
frame.

See Espressif's [ESP32-S3 datasheet](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
for its LCD/camera controller and the
[ESP32-P4 camera-controller guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32p4/api-reference/peripherals/camera_driver.html)
for the distinct hardware MIPI CSI receiver API.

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

`CameraModuleInfo` records a module's declared lens angle, optical-filter type,
IR pass wavelength where applicable, flex cable length, autofocus, and
night-vision capability. These are descriptive metadata, not sensor settings.
The seller's 650 nm option is an IR-cut daylight filter. The 850 nm night option
is a dual-pass filter for visible light and an 850 nm IR band; it does not emit
IR. A screenshot cannot prove a filter's spectral transmission. NiusCam exposes
the OV2640 manufacturer's documented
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
| `Esp32S3CamOv5640Fixed130()` | OV5640 fixed-focus, 130-degree lens |
| `Esp32S3CamOv5640Autofocus50mm()` | DVP-wired OV5640 AF, 50 mm flex (not `DC-5640`) |
| `AiThinkerEsp32CamOv2640Wide850nm()` | OV2640, 160-degree lens, visible + 850 nm dual-pass filter |
| `AiThinkerEsp32CamOv5640Fixed65()` | OV5640 fixed-focus, 65-degree lens |
| `XiaoEsp32S3SenseOv3660Standard()` | OV3660, 66-degree lens |
| `XiaoEsp32S3SenseOv2640Wide650nm()` | OV2640, 160-degree lens, 650 nm IR-cut daylight filter |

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
