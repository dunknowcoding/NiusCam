# OV5640 autofocus

NiusCam provides an optional autofocus controller for OV5640 modules with an
autofocus lens actuator. Fixed-focus OV5640 modules use the normal camera API
and do not need this header.

```cpp
#include <NiusCam.h>
#include <NiusCamAutofocus.h>

using namespace NiusCam;

Camera camera;
Autofocus autofocus;

void setup() {
  Result result = camera.begin();
  if (!result)
    return;

  result = autofocus.begin(camera, AutofocusMode::SingleShot);
  if (!result)
    return;

  result = autofocus.trigger();
  if (!result)
    return;

  AutofocusStatus focusInfo;
  result = autofocus.wait(focusInfo, 5000);
}
```

## Modes

| Mode | Behavior |
| --- | --- |
| `SingleShot` | Focus after `trigger()`, then hold the selected lens position |
| `Continuous` | Ask the sensor to continue evaluating and adjusting focus |

`begin()` loads the OV5640 autofocus firmware when the bundled Espressif build
does not provide an active autofocus implementation. The firmware is linked
only into sketches that include `<NiusCamAutofocus.h>`.

## Methods

| Method | Purpose |
| --- | --- |
| `begin(camera, mode, timeoutMs)` | Bind to an initialized OV5640 and initialize autofocus |
| `setMode(mode)` | Change single-shot or continuous behavior |
| `trigger()` | Start the selected autofocus operation |
| `status(info)` | Read initialized, focused, busy, and native status fields |
| `wait(info, timeoutMs)` | Poll until focus succeeds or the timeout expires |
| `end()` | Stop autofocus and release the controller binding |
| `available()` | Report whether the controller is initialized and usable |

The controller returns `Unsupported` for non-OV5640 sensors and `InvalidState`
when the camera has not been initialized.

## Hardware requirements

Autofocus requires more than detecting an OV5640 over SCCB/I2C. The module must
also provide the actuator supply and expose a compatible autofocus lens drive.
The parallel DVP signals, clock, voltage rails, connector orientation, and pin
mapping must match the board profile.

The exact ESP32-S3-CAM profile is available when module identity validation is
useful:

```cpp
Camera camera;
Config config;
const BoardProfile &board =
    BoardProfiles::Esp32S3CamOv5640Autofocus50mm();
Result result = camera.begin(board, config);
```

Normal sketches should start with `camera.begin()`. The default board profile
auto-detects OV2640 or OV5640 while retaining the board's wiring.

## Verification boundary

The installed OV5640 module was identified as PID `0x5640`; firmware loading,
single-shot triggering, and focused status `0x10` were reproduced. Five focus
cycles passed with 3.095-second mean latency and a 2.975-3.191 second range. Its
SCCB control and internal autofocus paths therefore work.

That particular installed module did not deliver VSYNC, HREF, or PCLK to the
board connector in JPEG or RGB565 tests. DVP mode, clocks, output enables, and
manual pad-level toggles were verified at sensor-register level; the commanded
sync levels did not appear at the corresponding ESP32 GPIO inputs. NiusCam
therefore does not claim a captured image, FPS, or image-quality result for that
module.
This distinction matters: successful register access and autofocus do not prove
that a replacement module is electrically compatible on its frame-data bus.
