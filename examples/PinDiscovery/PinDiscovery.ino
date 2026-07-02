// NiusCam PinDiscovery: locate where each OV5640 pad actually lands on the ESP32-S3.
//
// Motivation: on one ESP32-S3-CAM N16R8 + OV5640 AF module, SCCB works (chip ID and
// autofocus pass) and the data pads toggle, but VSYNC/HREF/PCLK never reach the
// *expected* board inputs, so DVP capture times out. Instead of assuming the pin map,
// this sketch commands the sensor's pads into GPIO mode over SCCB, drives them, and
// scans every safe ESP32-S3 GPIO for pins that follow - identifying the real routing of
// each pad (VSYNC, HREF, PCLK, D9..D2), or proving conclusively that a line never
// arrives (a module/connector contact fault no firmware can fix).
//
// Wiring assumptions (ESP32-S3-CAM N16R8): XCLK=15, SIOD=4, SIOC=5. Everything else is
// discovered, not assumed. Serial output at 115200.

#include <Arduino.h>
#include <Wire.h>

static const int kXclkPin = 15;
static const int kSdaPin = 4;
static const int kSclPin = 5;
static const uint8_t kOv5640Addr = 0x3C;

// Safe scan set for ESP32-S3 N16R8 (octal PSRAM): excludes XCLK/SDA/SCL, flash
// (26-32), octal PSRAM (33-37), UART0 (43/44), native USB (19/20).
static const int kScanPins[] = {0,  1,  2,  3,  6,  7,  8,  9,  10, 11, 12, 13,
                                14, 16, 17, 18, 21, 38, 39, 40, 41, 42, 45, 46,
                                47, 48};
static const int kScanCount = sizeof(kScanPins) / sizeof(kScanPins[0]);

// OV5640 pad-control registers.
// PAD OUTPUT ENABLE / VALUE / SELECT bank 01: FREX,VSYNC,HREF,PCLK,D9..D6 (bits 7..0)
// PAD OUTPUT ENABLE / VALUE / SELECT bank 02: D5..D0 (bits 7..2), GPIO1, GPIO0
static const uint16_t kRegEnable1 = 0x3017, kRegEnable2 = 0x3018;
static const uint16_t kRegValue1 = 0x301A, kRegValue2 = 0x301B;
static const uint16_t kRegSelect1 = 0x301D, kRegSelect2 = 0x301E;

struct PadBit {
  const char *name;
  uint16_t valueReg;
  uint8_t bit;
};
// The DVP-relevant pads. In 8-bit DVP mode the byte is sensor D[9:2].
static const PadBit kPads[] = {
    {"VSYNC", kRegValue1, 6}, {"HREF", kRegValue1, 5}, {"PCLK", kRegValue1, 4},
    {"D9", kRegValue1, 3},    {"D8", kRegValue1, 2},   {"D7", kRegValue1, 1},
    {"D6", kRegValue1, 0},    {"D5", kRegValue2, 7},   {"D4", kRegValue2, 6},
    {"D3", kRegValue2, 5},    {"D2", kRegValue2, 4},
};
static const int kPadCount = sizeof(kPads) / sizeof(kPads[0]);

static bool sccbWrite(uint16_t reg, uint8_t val) {
  Wire.beginTransmission(kOv5640Addr);
  Wire.write(uint8_t(reg >> 8));
  Wire.write(uint8_t(reg & 0xFF));
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static int sccbRead(uint16_t reg) {
  Wire.beginTransmission(kOv5640Addr);
  Wire.write(uint8_t(reg >> 8));
  Wire.write(uint8_t(reg & 0xFF));
  if (Wire.endTransmission() != 0)
    return -1;
  if (Wire.requestFrom(kOv5640Addr, uint8_t(1)) != 1)
    return -1;
  return Wire.read();
}

static void readAll(uint8_t mode, uint8_t out[]) {
  for (int i = 0; i < kScanCount; ++i)
    pinMode(kScanPins[i], mode);
  delay(2);
  for (int i = 0; i < kScanCount; ++i)
    out[i] = uint8_t(digitalRead(kScanPins[i]));
}

static void setAllPadValues(uint8_t v1, uint8_t v2) {
  sccbWrite(kRegValue1, v1);
  sccbWrite(kRegValue2, v2);
  delay(2);
}

void setup() {
  Serial.begin(115200);
  unsigned long start = millis();
  while (!Serial && millis() - start < 4000) {
  }
  delay(300);
  Serial.println();
  Serial.println("=== NiusCam OV5640 pad-to-GPIO discovery ===");

  // XCLK: many modules gate SCCB on a running clock.
  ledcAttach(kXclkPin, 20000000, 1);
  ledcWrite(kXclkPin, 1);
  delay(50);

  Wire.begin(kSdaPin, kSclPin, 100000);

  int idHi = sccbRead(0x300A), idLo = sccbRead(0x300B);
  Serial.printf("chip id: %02X%02X (expect 5640)\n", idHi, idLo);
  if (idHi != 0x56) {
    Serial.println("RESULT: SCCB FAIL - sensor not reachable; aborting.");
    return;
  }

  // Wake, then put every DVP pad into GPIO-output mode so we control its level.
  sccbWrite(0x3008, 0x02);
  delay(20);
  sccbWrite(kRegEnable1, 0xFF);
  sccbWrite(kRegEnable2, 0xFF);
  sccbWrite(kRegSelect1, 0xFF);
  sccbWrite(kRegSelect2, 0xFC);

  // Phase 1: find GPIOs strongly driven by the sensor (immune to our pulls).
  uint8_t lowUnderPullup[64], highUnderPulldown[64];
  setAllPadValues(0x00, 0x00);
  readAll(INPUT_PULLUP, lowUnderPullup); // a dead line reads 1 here
  setAllPadValues(0xFF, 0xFC);
  readAll(INPUT_PULLDOWN, highUnderPulldown); // a dead line reads 0 here

  Serial.println();
  Serial.println("-- GPIOs driven by sensor pads (follow commanded level) --");
  bool driven[64] = {false};
  int drivenCount = 0;
  for (int i = 0; i < kScanCount; ++i) {
    if (lowUnderPullup[i] == 0 && highUnderPulldown[i] == 1) {
      driven[i] = true;
      ++drivenCount;
      Serial.printf("  GPIO %d: DRIVEN\n", kScanPins[i]);
    }
  }
  if (drivenCount == 0)
    Serial.println("  (none)");

  // Phase 2: identify each pad by walking a one-hot high level across the pads.
  Serial.println();
  Serial.println("-- pad -> GPIO map (one-hot walk, read under pulldown) --");
  int vsyncGpio = -1, hrefGpio = -1, pclkGpio = -1;
  for (int p = 0; p < kPadCount; ++p) {
    uint8_t v1 = 0, v2 = 0;
    if (kPads[p].valueReg == kRegValue1)
      v1 = uint8_t(1u << kPads[p].bit);
    else
      v2 = uint8_t(1u << kPads[p].bit);
    setAllPadValues(v1, v2);
    uint8_t levels[64];
    readAll(INPUT_PULLDOWN, levels);
    Serial.printf("  %-5s ->", kPads[p].name);
    bool any = false;
    for (int i = 0; i < kScanCount; ++i) {
      if (levels[i] == 1 && driven[i]) {
        Serial.printf(" GPIO%d", kScanPins[i]);
        any = true;
        if (!strcmp(kPads[p].name, "VSYNC"))
          vsyncGpio = kScanPins[i];
        if (!strcmp(kPads[p].name, "HREF"))
          hrefGpio = kScanPins[i];
        if (!strcmp(kPads[p].name, "PCLK"))
          pclkGpio = kScanPins[i];
      }
    }
    if (!any)
      Serial.print(" (no GPIO follows - line does not reach the ESP32)");
    Serial.println();
  }

  // Phase 3: restore function mode and count real signal edges per driven pin.
  sccbWrite(kRegSelect1, 0x00);
  sccbWrite(kRegSelect2, 0x00);
  delay(50);
  Serial.println();
  Serial.println("-- edge counts over 100 ms in function mode (per driven pin) --");
  for (int i = 0; i < kScanCount; ++i) {
    if (!driven[i])
      continue;
    pinMode(kScanPins[i], INPUT);
    uint32_t edges = 0;
    int last = digitalRead(kScanPins[i]);
    uint32_t t0 = millis();
    while (millis() - t0 < 100) {
      int v = digitalRead(kScanPins[i]);
      if (v != last) {
        ++edges;
        last = v;
      }
    }
    Serial.printf("  GPIO %d: %lu edges\n", kScanPins[i], (unsigned long)edges);
  }

  Serial.println();
  Serial.println("-- verdict --");
  Serial.printf("expected VSYNC=6 HREF=7 PCLK=13; discovered VSYNC=%d HREF=%d PCLK=%d\n",
                vsyncGpio, hrefGpio, pclkGpio);
  if (vsyncGpio >= 0 && hrefGpio >= 0 && pclkGpio >= 0)
    Serial.println("RESULT: SYNC LINES FOUND - capture is recoverable with a remapped "
                   "pin profile.");
  else
    Serial.println("RESULT: one or more sync lines never reach any ESP32 GPIO - "
                   "module/connector contact fault; capture is not recoverable in "
                   "firmware.");
  Serial.println("=== discovery complete ===");
}

void loop() { delay(1000); }
