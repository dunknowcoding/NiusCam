#include <NiusCam.h>

using namespace NiusCam;

Camera camera;
Config config;

void setup() {
  Serial.begin(115200);
  delay(1000);

  config.useBalanced();
  config.frameSize = FrameSize::QSXGA;
  config.useDirectDma();

  Result result = camera.begin(config);
  if (!result) {
    Serial.print("Direct DMA unavailable: ");
    Serial.println(result.message());
    return;
  }

  Diagnostics info = camera.diagnostics();
  Serial.println(info.psramDmaEnabled ? "Direct DMA active"
                                      : "Direct DMA inactive");
}

void loop() {
  Frame frame = camera.capture();
  if (!frame) {
    Serial.println("Capture failed");
    delay(1000);
    return;
  }

  Serial.print("JPEG bytes: ");
  Serial.println(frame.size());
}
