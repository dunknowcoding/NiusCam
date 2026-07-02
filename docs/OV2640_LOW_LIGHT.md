# OV2640 low-light timing

OV2640 night operation is a sensor-timing problem, not a grayscale effect. The
sensor's documented automatic frame-rate control extends exposure by reducing
frame rate as illumination falls. It preserves color output and JPEG support.

NiusCam exposes the documented timing through an optional sensor-specific
object:

```cpp
#include <NiusCam.h>
#include <NiusCamOv2640.h>

using namespace NiusCam;

Camera camera;
Ov2640Controls ov2640;

void setup() {
  Config config;
  config.useBalanced();
  config.xclkHz = 24000000;

  Result result = camera.begin(config);
  if (result)
    result = ov2640.begin(camera);
  if (result)
    result = ov2640.automaticFrameRate60Hz();
}
```

## Controls

| Method | Documented timing at 24 MHz |
| --- | --- |
| `automaticFrameRate60Hz()` | 15 FPS down to 3.75 FPS for a 60 Hz lighting environment |
| `automaticFrameRate50Hz()` | 25 FPS down to 3.125 FPS for a 50 Hz lighting environment |
| `restoreTiming()` | Restore the three timing registers saved by `begin()` |

The 24 MHz requirement is enforced. These sequences come from OmniVision's
[OV2640 camera-module software application note](https://manualzz.com/doc/26457110/omnivision-ov2640-camera-module-software-application-notes).
The Espressif native register API represents OV2640 sensor bank 1 in the high
address byte; NiusCam handles that encoding internally.

The 60 Hz sequence was reproduced on attached hardware. The 50 Hz sequence is
implemented directly from the application note but was not physically verified
under a controlled 50 Hz lighting source.

Apply timing after the final frame-size change because sensor reconfiguration
can replace clock values. Call `restoreTiming()` before switching back to a
normal high-frame-rate workload.

## What software can and cannot provide

Automatic frame-rate control improves exposure when some light is present. It
does not generate infrared illumination. For the documented replacement family,
650 nm denotes the daylight IR-cut option, while the 850 nm night option uses a
visible + 850 nm dual-pass filter. Neither camera module includes an IR emitter;
the dual-pass version requires a separate 850 nm illuminator in true darkness.
Exact spectral transmission cannot be established from an RGB screenshot alone.

The AI-Thinker replacement module produced usable color images in a room lit
only by PC monitors after the documented 60 Hz timing was applied. No automatic
grayscale effect was used. See [Verified results](VERIFIED.md) for measured FPS
and decoded-image metrics.
