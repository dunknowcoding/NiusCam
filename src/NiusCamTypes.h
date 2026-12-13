#pragma once

#if !defined(ARDUINO_ARCH_ESP32)
#error "NiusCam requires the Espressif Arduino-ESP32 core."
#endif

#include <Arduino.h>
#if !__has_include(<esp_camera.h>)
#error "NiusCam requires esp_camera.h and a supported DVP target. A MIPI CSI sensor needs a separate camera backend."
#else
#include <esp_camera.h>
#endif

namespace NiusCam {

enum class Error : uint8_t {
  None = 0,
  InvalidArgument,
  InvalidState,
  Unsupported,
  NoMemory,
  CameraNotFound,
  SensorMismatch,
  CaptureFailed,
  StorageFailed,
  NetworkFailed,
  Timeout,
  NativeError
};

struct Result {
  Error error;
  esp_err_t native;

  Result(Error value = Error::None, esp_err_t nativeValue = ESP_OK)
      : error(value), native(nativeValue) {}
  explicit operator bool() const { return error == Error::None; }
  bool ok() const { return error == Error::None; }
  const char *message() const;
};

enum class PerformanceProfile : uint8_t { Eco, Balanced, Turbo, Custom };
enum class PixelFormat : uint8_t {
  Jpeg,
  Grayscale,
  RGB565,
  YUV422,
  Raw,
  RGB888
};
enum class FrameSize : uint8_t {
  R96x96,
  QQVGA,
  QCIF,
  HQVGA,
  R240x240,
  QVGA,
  CIF,
  HVGA,
  VGA,
  SVGA,
  XGA,
  HD,
  SXGA,
  UXGA,
  FHD,
  PHD,
  P3MP,
  QXGA,
  QHD,
  WQXGA,
  P_FHD,
  QSXGA
};
enum class BufferLocation : uint8_t { Psram, Dram };
enum class GrabMode : uint8_t { WhenEmpty, Latest };
enum class DmaMode : uint8_t { Staged, Direct };
enum class PowerState : uint8_t { Active, DriverOff, BoardPowerDown };
enum class SensorModel : uint8_t { Unknown, OV2640, OV3660, OV5640, Other };
enum class StorageBus : uint8_t { None, SdMmc1Bit, Spi };
enum class WhiteBalanceMode : uint8_t { Auto, Sunny, Cloudy, Office, Home };
enum class SpecialEffect : uint8_t {
  None,
  Negative,
  Grayscale,
  RedTint,
  GreenTint,
  BlueTint,
  Sepia
};
enum class GainCeiling : uint8_t { X2, X4, X8, X16, X32, X64, X128 };

struct SensorCapabilities {
  SensorModel model;
  uint16_t nativeWidth;
  uint16_t nativeHeight;
  FrameSize minimumFrameSize;
  FrameSize maximumFrameSize;
  uint32_t jpegFrameSizes;
  uint32_t grayscaleFrameSizes;
  uint32_t rgbFrameSizes;
  uint32_t rawFrameSizes;
  bool psramDma;
  bool sharpness;
  bool denoise;
};

struct CameraPins {
  int8_t pwdn, reset, xclk, sda, scl;
  int8_t d7, d6, d5, d4, d3, d2, d1, d0;
  int8_t vsync, href, pclk;
};

struct StoragePins {
  StorageBus bus;
  int8_t clk, cmdOrMosi, data0OrMiso, cs;
};

enum class OpticalFilter : uint8_t {
  Unspecified,
  IrCut650nm,
  VisibleAnd850nmDualPass
};

struct CameraModuleInfo {
  const char *name;
  uint16_t lensAngleDegrees;
  uint16_t declaredIrPassWavelengthNm;
  uint16_t flexCableLengthMm;
  bool autofocus;
  bool declaredNightVisionCapable;
  OpticalFilter declaredOpticalFilter;
};

struct BoardProfile {
  const char *name;
  CameraPins camera;
  StoragePins storage;
  SensorModel expectedSensor;
  bool verifiedCandidate;
  const CameraModuleInfo *module;
};

class BoardProfiles {
public:
  static const BoardProfile &Default();
  static const BoardProfile &Esp32S3CamN16R8();
  static const BoardProfile &AiThinkerEsp32Cam();
  static const BoardProfile &XiaoEsp32S3Sense();
  static const BoardProfile &Esp32S3CamOv2640Standard();
  static const BoardProfile &Esp32S3CamOv5640Fixed130();
  static const BoardProfile &Esp32S3CamOv5640Autofocus50mm();
  static const BoardProfile &AiThinkerEsp32CamOv2640Wide850nm();
  static const BoardProfile &AiThinkerEsp32CamOv5640Fixed65();
  static const BoardProfile &XiaoEsp32S3SenseOv5640();
  static const BoardProfile &XiaoEsp32S3SenseOv3660Standard();
  static const BoardProfile &XiaoEsp32S3SenseOv2640Wide650nm();
};

struct Config {
  Config();

  PerformanceProfile profile;
  PixelFormat pixelFormat;
  FrameSize frameSize;
  uint8_t jpegQuality;
  uint8_t frameBuffers;
  BufferLocation bufferLocation;
  GrabMode grabMode;
  uint32_t xclkHz;
  DmaMode dmaMode;
  // Compatibility alias from 0.1.x. Prefer useDirectDma().
  bool psramDma;
  bool validateSensor;

  static Config Eco();
  static Config Balanced();
  static Config Turbo();

  Config &useEco();
  Config &useBalanced();
  Config &useTurbo();
  Config &useStagedDma();
  Config &useDirectDma();
};

struct Diagnostics {
  bool initialized;
  bool psramAvailable;
  bool psramDmaRequested;
  bool psramDmaEnabled;
  DmaMode dmaModeRequested;
  DmaMode dmaModeActive;
  SensorModel sensor;
  uint16_t sensorPid;
  uint32_t freeHeap;
  uint32_t freePsram;
  PowerState powerState;
};

pixformat_t nativePixelFormat(PixelFormat format);
framesize_t nativeFrameSize(FrameSize size);
SensorModel identifySensor(const sensor_id_t &id);
const char *sensorName(SensorModel model);
const SensorCapabilities &sensorCapabilities(SensorModel model);
bool supports(const SensorCapabilities &capabilities, PixelFormat format,
              FrameSize size);

} // namespace NiusCam
