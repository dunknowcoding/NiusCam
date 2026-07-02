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

An exact profile is available for an electrically compatible, DVP-wired
OV5640 AF module when sensor identity validation is useful:

```cpp
Camera camera;
Config config;
const BoardProfile &board =
    BoardProfiles::Esp32S3CamOv5640Autofocus50mm();
Result result = camera.begin(board, config);
```

Normal sketches should start with `camera.begin()`. The default board profile
auto-detects OV2640 or OV5640 while retaining the board's wiring.

This profile does not make a MIPI module compatible with the ESP32 DVP port.
In particular, the tested 50 mm flex marked `DC-5640` routes pins 12/14,
16/18, and 20/22 as two MIPI data lanes and a MIPI clock lane. It is not a DVP
module and must not be used with this profile.

## Verification boundary

The installed `DC-5640` responded with PID `0x5640`, accepted autofocus
firmware, and returned status `0x10`. The seller's module drawing subsequently
confirmed that its flex is wired for MIPI CSI-2, while the ESP32-S3 camera port
accepts parallel DVP. It also requires a dedicated actuator supply on the flex
that the published OV2640 baseboard connector does not provide.

Those command/status results verify only SCCB communication and the sensor's
internal AF state machine. Without a captured image or independently observed
lens travel, they do **not** verify physical autofocus. NiusCam therefore makes
no capture, FPS, image-quality, or physical-focus claim for that module.
