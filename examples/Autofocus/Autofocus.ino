#include <NiusCam.h>
#include <NiusCamAutofocus.h>

using namespace NiusCam;

Camera camera;
Autofocus autofocus;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Config config;
  config.useBalanced();
  Result result = camera.begin(config);
  if (!result) {
    Serial.print("Camera initialization failed: ");
    Serial.println(result.message());
    return;
  }

  Diagnostics cameraInfo = camera.diagnostics();
  Serial.print("Detected sensor: ");
  Serial.println(sensorName(cameraInfo.sensor));

  result = autofocus.begin(camera, AutofocusMode::SingleShot);
  if (!result) {
    Serial.print("Autofocus is unavailable: ");
    Serial.println(result.message());
    return;
  }

  Serial.println("Starting one autofocus cycle...");
  result = autofocus.trigger();
  if (!result) {
    Serial.print("Autofocus trigger failed: ");
    Serial.println(result.message());
    return;
  }

  AutofocusStatus focusInfo;
  result = autofocus.wait(focusInfo);
  if (!result) {
    Serial.print("Autofocus wait failed: ");
    Serial.println(result.message());
    return;
  }

  Serial.print("Autofocus completed; focused=");
  Serial.print(focusInfo.focused ? "yes" : "no");
  Serial.print(", sensor status=0x");
  Serial.println(focusInfo.nativeStatus, HEX);
}

void loop() {
  Frame frame = camera.capture();
  if (frame) {
    Serial.print("Focused frame: ");
    Serial.print(frame.width());
    Serial.print('x');
    Serial.print(frame.height());
    Serial.print(", ");
    Serial.print(frame.size());
    Serial.println(" bytes");
  } else {
    Serial.println("Capture failed");
  }
  delay(1000);
}
