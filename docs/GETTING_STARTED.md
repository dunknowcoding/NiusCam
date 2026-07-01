# Getting started

This guide takes a new Arduino IDE installation through board-package setup,
NiusCam installation, board selection, first upload, and a successful camera
capture.

## Before you begin

You need:

- Arduino IDE 2.x
- One [supported camera board](HARDWARE.md)
- A data-capable USB cable or, for AI-Thinker ESP32-CAM, a suitable
  USB-to-serial adapter
- A stable power source
- Arduino-ESP32 3.x
- A microSD card only for storage examples

NiusCam does not require a separately installed camera library.

## Install the ESP32 platform

### Add the package index

1. Open **File > Preferences** on Windows/Linux, or
   **Arduino IDE > Settings** on macOS.
2. Find **Additional boards manager URLs**.
3. Add:

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

4. If other URLs already exist, use the list editor and place each URL on its
   own line.
5. Select **OK**.

### Install Arduino-ESP32

1. Open **Tools > Board > Boards Manager**.
2. Search for `esp32`.
3. Find **esp32 by Espressif Systems**.
4. Install a **3.x** release. Version 3.3.10 is the physically verified version;
   3.0.7 is also compile-verified.
5. Restart Arduino IDE if the board menu does not refresh.

Do not install an independent copy of `esp32-camera`. Espressif includes it in
the board platform, and duplicate installations can select incompatible
headers or object files.

Reference: [Installing Arduino-ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
in Espressif's official documentation.

## Install NiusCam

### Release ZIP

1. Download the NiusCam release ZIP.
2. In Arduino IDE, select **Sketch > Include Library > Add .ZIP Library**.
3. Select the ZIP itself; do not extract it first.
4. Check **File > Examples > NiusCam**.

Reference: Arduino's official
[Installing libraries guide](https://docs.arduino.cc/software/ide-v2/tutorials/ide-v2-installing-a-library/).

### Source checkout

Copy or clone the library to the sketchbook library directory:

```text
<sketchbook>/libraries/NiusCam/
├── library.properties
├── src/
├── examples/
└── docs/
```

Find the configured sketchbook location in Arduino IDE Preferences. Restart the
IDE after adding a source checkout.

## Configure the target board

### ESP32-S3-CAM N16R8

Select **Tools > Board > esp32 > ESP32S3 Dev Module**, then set:

| Option | Value |
| --- | --- |
| Flash Size | 16MB |
| PSRAM | OPI PSRAM |
| Partition Scheme | Any scheme large enough for the sketch; the verified build used a 3 MB application partition |

This module normally exposes a USB-to-UART bridge. Select its serial port under
**Tools > Port**.

### AI-Thinker ESP32-CAM

Select **Tools > Board > esp32 > AI Thinker ESP32-CAM** and retain its standard
memory settings.

Typical upload wiring requires 5 V, GND, TX-to-RX, RX-to-TX, and GPIO0 held low
during reset to enter the bootloader. Remove the GPIO0-to-GND connection and
reset after upload. Adapter layouts vary; verify its voltage and pin labels.

> Use a stable 5 V supply for the module. The 3.3 V output of a small serial
> adapter is often insufficient for camera and radio current peaks.

### XIAO ESP32-S3 Sense

Select **Tools > Board > esp32 > XIAO_ESP32S3**, then set **PSRAM: OPI PSRAM**.
The Sense expansion board must be fully seated and the camera ribbon contacts
must face the correct direction.

If upload or serial enumeration becomes stuck, enter the ROM bootloader using
the board's documented BOOT/RESET sequence, select the reappearing port, and
upload again.

## Run BasicCapture

1. Open **File > Examples > NiusCam > BasicCapture**.
2. Confirm the selected board, memory options, and port.
3. Select **Upload**.
4. Open Serial Monitor at **115200 baud**.
5. Reset the board once if the monitor attached after setup completed.

A healthy startup reports the detected OV2640 or OV3660, free heap, free PSRAM,
then repeated frame dimensions and JPEG byte counts.

The call is deliberately simple:

```cpp
Camera camera;
Result result = camera.begin();
```

`camera.begin()` selects the built-in board profile at compile time:

- XIAO ESP32-S3 target: XIAO ESP32-S3 Sense profile
- Original ESP32 target: AI-Thinker ESP32-CAM profile
- Other ESP32-S3 target: ESP32-S3-CAM N16R8 profile

Pass an explicit `BoardProfile` only for a different wiring layout or when a
generic Arduino board selection cannot identify the intended module.

## Validate the installation

Before building a larger project, check these points:

- The detected sensor name matches the installed sensor.
- `freePsram` is non-zero on a PSRAM-equipped board.
- Captured width and height match the selected profile.
- Frame size is non-zero and changes naturally with scene content.
- No brownout or repeated reset appears in Serial Monitor.

Next, open the example for the feature you need:

| Goal | Example | Detailed guide |
| --- | --- | --- |
| Change image settings | `FullControl` | [Configuration](CONFIGURATION.md) |
| Save JPEG files | `SaveToSD` | [Storage](STORAGE.md) |
| Reduce active camera resources | `PowerModes` | [API lifecycle](API.md#camera-lifecycle) |
| View from a browser | `HttpStream` | [Streaming](STREAMING.md) |
| Build a low-latency receiver | `UdpStream` | [Streaming](STREAMING.md) and [UDP protocol](UDP_PROTOCOL.md) |

If the first capture does not succeed, use the symptom-based
[troubleshooting guide](TROUBLESHOOTING.md).
