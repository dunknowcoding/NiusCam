#include <NiusCam.h>
#include <NiusCamOv2640.h>

using namespace NiusCam;

Camera camera;
Ov2640Controls ov2640;

void setup() {
  Serial.begin(115200);

  Config config;
  config.useBalanced();
  config.xclkHz = 24000000;

  Result result = camera.begin(config);
  if (!result) {
    Serial.print("Camera initialization failed: ");
    Serial.println(result.message());
    return;
  }

  result = ov2640.begin(camera);
  if (result)
    result = ov2640.automaticFrameRate60Hz();
  if (!result) {
    Serial.print("OV2640 timing setup failed: ");
    Serial.println(result.message());
    return;
  }

  Serial.println("Automatic low-light frame-rate timing is active");
}

void loop() {
  Frame frame = camera.capture();
  if (frame) {
    Serial.print("JPEG bytes: ");
    Serial.println(frame.size());
  } else {
    Serial.println("Capture failed");
  }
}
