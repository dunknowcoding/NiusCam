# NiusCam API

## Camera lifecycle

`Camera::begin(board, config)` initializes the board wiring, detects the sensor, validates its model, and applies the selected buffers and clock. `capture()` returns a move-only `Frame`. `end()` releases the driver. `suspend()` can deinitialize the driver or assert the physical PWDN signal when the selected board exposes it; `resume()` restores the previous configuration.

`reconfigure(config)` performs a controlled restart and restores the previous working configuration if the replacement cannot initialize. `recover()` restarts the current configuration after a capture or native-driver fault. No frame may remain alive while the camera is reconfigured, recovered, suspended, or ended.

`Camera` deliberately adds no mutex or background capture task. Serialize lifecycle and capture calls in one task, or provide application-level locking when multiple tasks share a camera. An HTTP stream owns capture while its client is connected; do not capture concurrently from `loop()`.

## Configuration

`Config` exposes the pixel format, frame size, JPEG quality, buffer count and location, grab mode, XCLK frequency, PSRAM DMA request, and sensor validation. For object-style sketches, create a `Config` and call `useEco()`, `useBalanced()`, or `useTurbo()` before editing fields. The static `Eco()`, `Balanced()`, and `Turbo()` factories remain available for compact expressions.

PSRAM DMA is applied on ESP32-S2/S3 when supported by both the detected sensor and the installed Arduino-ESP32 core. It is ignored on the original ESP32 and vetoed for OV3660, whose verified path is more stable without it. Diagnostics distinguish requested from enabled DMA.

## Sensor controls

`camera.sensor()` returns `SensorControls`, with methods for frame size, pixel format, JPEG quality, brightness, contrast, saturation, sharpness, denoise, sensor and DSP automatic exposure, manual exposure, auto/manual gain, typed gain ceiling, typed white balance, mirroring, flipping, correction stages, downsize, typed effects, test pattern, and reset. `camera.capabilities()` reports the detected sensor's native dimensions, minimum/maximum frame size, output families, DMA path, and optional sharpness/denoise controls. `supports(capabilities, format, size)` checks a combination before reconfiguration. OV2640 exposes neither sharpness nor denoise; its other listed controls are available. OV5640 is represented but remains unverified on physical hardware.

Methods validate portable ranges and return `Result`. Sensor-specific unsupported operations return `Error::Unsupported` where the underlying driver exposes no operation. `native()` provides the Espressif `sensor_t*` escape hatch for registers, PLL, raw windows, and autofocus features.

## Diagnostics and errors

`diagnostics()` reports initialization, detected sensor and PID, PSRAM availability, free heap/PSRAM, requested DMA mode, and lifecycle state. Every fallible setup/control/storage/transport operation returns `Result`, which contains a portable `Error`, native `esp_err_t`, and short English message.

## Storage

`storage.begin()` selects SD_MMC or SPI from the automatically selected board profile. Pass a `BoardProfile` only for custom hardware. `storage.info()` reports capacity, used space, and free space. `saveJpeg()` optionally writes through a `.part` file and renames after a complete flush. It accepts an optional progress callback containing completed/total bytes, elapsed time, measured throughput, and ETA. `saveNextJpeg()` allocates a collision-free sequence name. `recordJpegs()` captures an explicitly bounded count at a fixed interval.

The library does not format cards. Format media as FAT before use.

## Streaming

`HttpStreamServer` serves a compact browser page, a single JPEG endpoint, and MJPEG. It does not configure Wi-Fi, so applications retain network and power-policy control.

`UdpFrameSender` sends JPEG frames to a unicast receiver. It does not retransmit, pace to a target bitrate, or hide packet loss. The packet format is documented in [UDP_PROTOCOL.md](UDP_PROTOCOL.md).
