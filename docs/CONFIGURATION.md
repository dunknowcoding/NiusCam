# Configuration and profiles

`Config` controls the camera-driver setup performed by `camera.begin()` or
`camera.reconfigure()`. It is a plain, typed value: apply a profile, modify the
fields that matter to the application, then pass it to the camera.

## Profile defaults

| Field | Eco | Balanced | Turbo |
| --- | ---: | ---: | ---: |
| `profile` | `Eco` | `Balanced` | `Turbo` |
| `pixelFormat` | `Jpeg` | `Jpeg` | `Jpeg` |
| `frameSize` | `QVGA` | `VGA` | `VGA` |
| Dimensions | 320 x 240 | 640 x 480 | 640 x 480 |
| `jpegQuality` | 16 | 12 | 14 |
| `frameBuffers` | 1 | 2 | 3 |
| `bufferLocation` | `Psram` | `Psram` | `Psram` |
| `grabMode` | `WhenEmpty` | `Latest` | `Latest` |
| `xclkHz` | 10,000,000 | 20,000,000 | 20,000,000 |
| `psramDma` | `false` | `false` | `true` |
| `validateSensor` | `true` | `true` | `true` |

`Config config;` starts with Balanced defaults.

### Eco

Use Eco when memory footprint, clocking, and an explicit capture cadence matter
more than fresh-frame throughput. It uses one frame buffer and waits until that
buffer is returned before filling it again.

Eco reduces controllable camera-side resources; it is not a complete board
power measurement. Wi-Fi mode, radio sleep, CPU frequency, illumination, SD
activity, regulator efficiency, and application duty cycle remain under the
application's control.

### Balanced

Balanced is the default for general capture, storage, and initial integration.
Two buffers and Latest mode reduce stale frames while avoiding Turbo's third
buffer and DMA request.

### Turbo

Turbo prioritizes delivered frame rate and low-latency consumption. Three
buffers let capture continue while the application handles the newest frame.
It requests PSRAM DMA, but NiusCam enables that request only when the SoC,
Arduino-ESP32 version, and detected sensor support the verified path.

More buffers consume more PSRAM. Turbo does not improve the sensor's optical
exposure time or maximum output rate, and it can increase current consumption.

## Apply and customize a profile

```cpp
Config config;
config.useBalanced();
config.frameSize = FrameSize::SVGA;
config.jpegQuality = 10;

Result result = camera.begin(config);
```

The object methods return the config object, so advanced code may chain them,
but one statement per setting is easier to read and debug.

After startup, use `camera.reconfigure(config)` when a driver-level field must
change. NiusCam performs a controlled restart and attempts to restore the last
working configuration if the new one cannot initialize.

No `Frame` may remain alive during reconfiguration. Release it first:

```cpp
frame.release();
Result result = camera.reconfigure(config);
```

## Config fields

| Field | Meaning | Validity and guidance |
| --- | --- | --- |
| `profile` | Descriptive profile identity | Set by the profile method; use `Custom` when an application wants to label a fully independent configuration |
| `pixelFormat` | Sensor output format | Must be supported with the selected frame size by the sensor capability table |
| `frameSize` | Sensor output dimensions | Limited by the expected/detected sensor |
| `jpegQuality` | Sensor JPEG quantization value | 0-63; lower means higher quality and usually a larger frame |
| `frameBuffers` | Driver frame-buffer count | At least 1; more buffers use more memory and usually improve continuous delivery |
| `bufferLocation` | PSRAM or internal DRAM | PSRAM is recommended for camera images; DRAM is limited and best reserved for small frames |
| `grabMode` | What happens when buffers are occupied | `WhenEmpty` waits; `Latest` keeps acquisition moving and favors the newest frame |
| `xclkHz` | External sensor clock | Accepted range 1-40 MHz; use verified profile values unless the sensor datasheet and board signal integrity justify a change |
| `psramDma` | Request direct DMA to PSRAM | Capability-gated and available only on supported ESP32-S2/S3/core/sensor paths |
| `validateSensor` | Enforce expected sensor identity | Keep enabled for built-in profiles; disabling it removes an important wiring/profile safety check |

## Pixel formats

| Value | Description | Typical use |
| --- | --- | --- |
| `PixelFormat::Jpeg` | Sensor-produced JPEG | Storage, HTTP, MJPEG, UDP, and efficient capture |
| `PixelFormat::Grayscale` | One-channel intensity data | Vision preprocessing and lower bytes per pixel |
| `PixelFormat::RGB565` | Packed 16-bit RGB | Displays and direct pixel processing |
| `PixelFormat::YUV422` | Packed luminance/chrominance | Vision and color conversion pipelines |
| `PixelFormat::RGB888` | 24-bit RGB | High-fidelity pixel access at substantial memory cost |
| `PixelFormat::Raw` | Sensor raw path | Currently rejected for the verified OV2640/OV3660 configurations |

HTTP, MJPEG, UDP, and `Storage::saveJpeg()` require JPEG input. NiusCam does not
silently re-encode uncompressed frames.

## Frame sizes

The enum is ordered from small to large. Availability still depends on sensor
and pixel format.

| Value | Dimensions | Value | Dimensions |
| --- | ---: | --- | ---: |
| `R96x96` | 96 x 96 | `QQVGA` | 160 x 120 |
| `QCIF` | 176 x 144 | `HQVGA` | 240 x 176 |
| `R240x240` | 240 x 240 | `QVGA` | 320 x 240 |
| `CIF` | 400 x 296 | `HVGA` | 480 x 320 |
| `VGA` | 640 x 480 | `SVGA` | 800 x 600 |
| `XGA` | 1024 x 768 | `HD` | 1280 x 720 |
| `SXGA` | 1280 x 1024 | `UXGA` | 1600 x 1200 |
| `FHD` | 1920 x 1080 | `PHD` | 720 x 1280 |
| `P3MP` | 864 x 1536 | `QXGA` | 2048 x 1536 |
| `QHD` | 2560 x 1440 | `WQXGA` | 2560 x 1600 |
| `P_FHD` | 1080 x 1920 | `QSXGA` | 2560 x 1920 |

Before reconfiguration, check a combination against the active sensor:

```cpp
const SensorCapabilities &caps = camera.capabilities();
bool allowed = supports(caps, PixelFormat::Jpeg, FrameSize::UXGA);
```

## JPEG quality and frame rate

JPEG file size is scene-dependent. Fine texture, noise, high gain, and a lower
quality number all tend to increase the output size. Larger JPEGs require more
storage bandwidth and network airtime and may reduce delivered frame rate.

A practical tuning order is:

1. Start with Balanced at VGA and quality 12.
2. Confirm stable capture and memory headroom.
3. Choose the required resolution.
4. Adjust JPEG quality for image detail and file size.
5. Move to Turbo only if delivered frame freshness or throughput requires it.
6. Measure again with the real lighting, lens, Wi-Fi, and storage card.

## Sensor and optical-module notes

- OV2640 modules with different lens angles or IR filters use the same sensor
  controls. Lens angle and wavelength are metadata, not `Config` fields. For
  the manufacturer's 24 MHz automatic low-light timing, see
  [OV2640 low-light timing](OV2640_LOW_LIGHT.md).
- OV5640 supports the larger `QSXGA` capability range and optional autofocus.
  Include `<NiusCamAutofocus.h>` only when an AF lens is installed.
- A replacement module must preserve the board's DVP pinout, voltage rails,
  clocking, and connector orientation. Detecting the sensor over SCCB does not
  prove that its parallel frame bus is compatible.
- IR illumination and mechanical IR-cut filters are application-controlled
  unless the module exposes them through a separately configured GPIO path.

## Buffer behavior and frame ownership

Every captured `Frame` holds a driver buffer until it is released or leaves
scope. Holding all configured buffers stops or constrains further acquisition.

```cpp
{
  Frame frame = camera.capture();
  if (frame) {
    // Consume frame.data() before leaving this scope.
  }
} // Buffer is returned automatically here.
```

Do not keep a pointer returned by `frame.data()` after releasing the frame.
NiusCam does not copy the JPEG.

## Sensor controls versus driver configuration

Use `Config` for fields that allocate buffers or initialize the camera driver.
Use `SensorControls` for live sensor settings:

```cpp
SensorControls sensor = camera.sensor();
sensor.brightness(1);                 // -2 to 2
sensor.contrast(0);                   // -2 to 2
sensor.saturation(0);                 // -2 to 2
sensor.sharpness(0);                  // -3 to 3, sensor-dependent
sensor.denoise(2);                    // 0 to 8, sensor-dependent
sensor.automaticExposure(true);
sensor.dspAutomaticExposure(true);
sensor.exposureLevel(0);              // -2 to 2
sensor.automaticGain(true);
sensor.gainCeiling(GainCeiling::X8);
sensor.automaticWhiteBalance(true);
sensor.whiteBalanceGain(true);
sensor.whiteBalanceMode(WhiteBalanceMode::Auto);
sensor.horizontalMirror(false);
sensor.verticalFlip(false);
sensor.lensCorrection(true);
```

Each operation returns `Result`. Setting multiple controls without checking is
acceptable for an exploratory sketch, but production code should stop or log
when a required setting is unsupported.

Manual exposure or gain generally requires disabling the matching automatic
loop first. Exact sensor units are defined by Espressif's sensor driver rather
than normalized into milliseconds or ISO values.

## PSRAM DMA diagnostics

A request is not the same as an enabled DMA path:

```cpp
Diagnostics info = camera.diagnostics();
Serial.println(info.psramDmaRequested ? "DMA requested" : "DMA not requested");
Serial.println(info.psramDmaEnabled ? "DMA enabled" : "DMA not enabled");
```

On Arduino-ESP32 versions before the required camera API, on the original
ESP32, or on a capability-vetoed sensor, `psramDmaEnabled` remains false.

## Native access

Use native access only for a sensor-specific feature not represented by the
portable API:

```cpp
SensorControls sensor = camera.sensor();
sensor_t *native = sensor.native();
if (native) {
  // Consult the exact Espressif sensor driver before register access.
}
```

Native operations bypass NiusCam's range, capability, and portability checks.
Keep them isolated and verify them on every supported sensor revision.
