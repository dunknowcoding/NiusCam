// Dump JPEG frames over serial as base64 for host-side decoding and visual
// verification - no SD card, Wi-Fi, or display needed. A host script watches for the
// markers, base64-decodes the payload, and saves a .jpg:
//
//   <<<JPEG_BEGIN <width>x<height> <bytes>>>>
//   ...base64...
//   <<<JPEG_END>>>
//
// Verified on the Seeed Studio XIAO ESP32-S3 Sense (OV3660): decoded frames open as
// valid images of the live scene.
#include <NiusCam.h>
#include <base64.h>

using namespace NiusCam;

Camera camera;
bool ready = false;

void setup() {
  Serial.begin(115200);
  delay(1500);
  Result result = camera.begin();
  if (!result) {
    Serial.printf("init failed: %s (0x%x)\n", result.message(), result.native);
    return;
  }
  Diagnostics info = camera.diagnostics();
  Serial.printf("ready sensor=%s heap=%u psram=%u\n", sensorName(info.sensor),
                (unsigned)info.freeHeap, (unsigned)info.freePsram);
  // Let auto-exposure and white balance settle before publishing frames.
  for (int i = 0; i < 10; i++) {
    Frame f = camera.capture();
    delay(100);
  }
  ready = true;
}

void loop() {
  if (!ready) {
    delay(1000);
    return;
  }
  Frame frame = camera.capture();
  if (frame) {
    Serial.printf("<<<JPEG_BEGIN %ux%u %u>>>\n", frame.width(), frame.height(),
                  (unsigned)frame.size());
    Serial.println(base64::encode(frame.data(), frame.size()));
    Serial.println("<<<JPEG_END>>>");
  } else {
    Serial.println("capture failed");
  }
  delay(3000);
}
