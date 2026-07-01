#include <NiusCam.h>

using namespace NiusCam;

Camera camera;

void setup() {
  Serial.begin(115200);
  Config config;
  config.useEco();
  Result result = camera.begin(config);
  if (!result)
    Serial.printf("Camera: %s\n", result.message());
}

void loop() {
  Frame frame = camera.capture();
  Serial.println(frame ? "Captured" : "Capture failed");
  frame.release();

  // BoardPowerDown is available only when the camera PWDN pin is wired.
  Result result = camera.suspend(PowerState::BoardPowerDown);
  if (!result && result.error == Error::Unsupported)
    camera.suspend(PowerState::DriverOff);
  delay(5000);
  camera.resume();
  delay(1000);
}
