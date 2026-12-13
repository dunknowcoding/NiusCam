// Seeed XIAO ESP32-S3 Sense DVP expansion board, OV5640 revision.
// For mixed inventory, run BasicCapture first to identify the sensor.
#include <NiusCam.h>

NiusCam::Camera camera;
bool initialized;

void setup() {
  Serial.begin(115200);
  delay(1000);
  NiusCam::Config config = NiusCam::Config::Balanced();
  config.validateSensor = true;
  NiusCam::Result result = camera.begin(
      NiusCam::BoardProfiles::XiaoEsp32S3SenseOv5640(), config);
  if (!result) {
    Serial.println(result.message());
    return;
  }
  initialized = true;
  Serial.println(NiusCam::sensorName(camera.diagnostics().sensor));
}

void loop() {
  delay(1000);
  if (!initialized) return;
  NiusCam::Frame frame = camera.capture();
  if (!frame) {
    Serial.println("Capture failed");
    return;
  }
  Serial.print(frame.width());
  Serial.print('x');
  Serial.print(frame.height());
  Serial.print(", bytes = ");
  Serial.println(frame.size());
}
