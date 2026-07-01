#include <NiusCam.h>

using namespace NiusCam;

Camera camera;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Result result = camera.begin();
  if (!result) {
    Serial.printf("Camera error: %s (0x%x)\n", result.message(), result.native);
    return;
  }
  Diagnostics info = camera.diagnostics();
  Serial.print("Ready: ");
  Serial.print(sensorName(info.sensor));
  Serial.print(", heap=");
  Serial.print(info.freeHeap);
  Serial.print(", PSRAM=");
  Serial.println(info.freePsram);
}

void loop() {
  Frame frame = camera.capture();
  if (frame) {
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
