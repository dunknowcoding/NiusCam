#include <NiusCam.h>
#include <NiusCamHttp.h>
#include <WiFi.h>

using namespace NiusCam;

Camera camera;
HttpStreamServer server;

void setup() {
  Serial.begin(115200);
  Config config;
  config.useTurbo();
  Result result = camera.begin(config);
  if (!result) {
    Serial.printf("Camera: %s\n", result.message());
    return;
  }

  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  if (!WiFi.softAP("NiusCam", "niuscam-demo")) {
    Serial.println("SoftAP failed");
    return;
  }
  result = server.begin(camera);
  if (!result) {
    Serial.printf("HTTP: %s\n", result.message());
    return;
  }
  Serial.printf("Open http://%s/\n", WiFi.softAPIP().toString().c_str());
}

void loop() { delay(1000); }
