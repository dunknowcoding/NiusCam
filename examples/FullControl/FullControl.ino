#include <NiusCam.h>

using namespace NiusCam;

Camera camera;

void setup() {
  Serial.begin(115200);
  Config config;
  config.useBalanced();
  config.frameSize = FrameSize::SVGA;
  config.jpegQuality = 10;
  Result result = camera.begin(config);
  if (!result) {
    Serial.printf("Camera error: %s\n", result.message());
    return;
  }

  SensorControls sensor = camera.sensor();
  sensor.brightness(0);
  sensor.contrast(0);
  sensor.saturation(0);
  sensor.automaticExposure(true);
  sensor.dspAutomaticExposure(true);
  sensor.automaticGain(true);
  sensor.automaticWhiteBalance(true);
  sensor.lensCorrection(true);
  sensor.horizontalMirror(false);
  sensor.verticalFlip(false);

  // Escape hatch for a sensor-specific feature:
  // sensor.native()->set_reg(sensor.native(), registerAddress, mask, value);
}

void loop() {
  Frame frame = camera.capture();
  Serial.println(frame ? "Frame ready" : "Capture failed");
  delay(1000);
}
