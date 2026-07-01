#include <NiusCam.h>
#include <NiusCamUdp.h>
#include <WiFi.h>

using namespace NiusCam;

Camera camera;
UdpFrameSender sender;
uint32_t sentFrames = 0;
uint32_t sendFailures = 0;
uint32_t reportStarted = 0;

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
  WiFi.softAP("NiusCam-UDP", "niuscam-demo");
  // The first SoftAP client normally receives 192.168.4.2.
  // Replace this address when your receiver uses another address.
  result = sender.begin(IPAddress(192, 168, 4, 2));
  if (!result)
    Serial.printf("UDP: %s\n", result.message());
  reportStarted = millis();
}

void loop() {
  Frame frame = camera.capture();
  if (!frame) {
    Serial.println("Capture failed");
    return;
  }
  Result result = sender.send(frame);
  if (result)
    ++sentFrames;
  else {
    ++sendFailures;
    Serial.print("UDP send failed: ");
    Serial.println(result.message());
  }
  if (millis() - reportStarted >= 5000) {
    Serial.print("UDP progress: frames=");
    Serial.print(sentFrames);
    Serial.print(" failures=");
    Serial.print(sendFailures);
    Serial.print(" average_fps=");
    Serial.println(sentFrames * 1000.0f / (millis() - reportStarted), 2);
    sentFrames = sendFailures = 0;
    reportStarted = millis();
  }
}
