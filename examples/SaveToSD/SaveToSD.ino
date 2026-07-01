#include <NiusCam.h>
#include <NiusCamStorage.h>

using namespace NiusCam;

Camera camera;
Storage storage;

void showProgress(const TransferProgress &progress, void *) {
  Serial.print("Writing [");
  const size_t percent =
      progress.totalBytes ? progress.completedBytes * 100 / progress.totalBytes
                          : 0;
  for (size_t marker = 0; marker < 20; ++marker)
    Serial.print(marker < percent / 5 ? '#' : '.');
  Serial.print("] ");
  Serial.print(percent);
  Serial.print("%  ");
  Serial.print(progress.completedBytes);
  Serial.print('/');
  Serial.print(progress.totalBytes);
  Serial.print(" bytes  ");
  Serial.print(progress.bytesPerSecond / 1024.0f, 1);
  Serial.print(" KiB/s  ETA ");
  Serial.print(progress.etaSeconds, 1);
  Serial.println('s');
}

void setup() {
  Serial.begin(115200);
  Result result = camera.begin();
  if (!result) {
    Serial.printf("Camera: %s\n", result.message());
    return;
  }
  result = storage.begin();
  if (!result) {
    Serial.printf("SD: %s\n", result.message());
    return;
  }

  Serial.println("Capturing JPEG...");
  Frame frame = camera.capture();
  if (!frame) {
    Serial.println("Capture failed: no frame was returned");
    return;
  }
  Serial.print("Captured ");
  Serial.print(frame.size());
  Serial.println(" bytes; writing /NIUSCAM.JPG");
  result = storage.saveJpeg(frame, "/NIUSCAM.JPG", true, showProgress);
  if (!result) {
    Serial.print("Write failed: ");
    Serial.println(result.message());
    return;
  }
  Serial.println("Write complete and atomically committed.");
}

void loop() {}
