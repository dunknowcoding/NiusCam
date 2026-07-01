#include "NiusCamTypes.h"

#include <esp_heap_caps.h>

namespace NiusCam {

const char *Result::message() const {
  switch (error) {
  case Error::None:
    return "ok";
  case Error::InvalidArgument:
    return "invalid argument";
  case Error::InvalidState:
    return "invalid state";
  case Error::Unsupported:
    return "unsupported";
  case Error::NoMemory:
    return "out of memory";
  case Error::CameraNotFound:
    return "camera not found";
  case Error::SensorMismatch:
    return "sensor does not match board profile";
  case Error::CaptureFailed:
    return "frame capture failed";
  case Error::StorageFailed:
    return "storage operation failed";
  case Error::NetworkFailed:
    return "network operation failed";
  case Error::Timeout:
    return "operation timed out";
  case Error::NativeError:
    return "ESP32 camera driver error";
  }
  return "unknown error";
}

static const BoardProfile kS3Cam = {
    "ESP32-S3-CAM N16R8",
    {-1, -1, 15, 4, 5, 16, 17, 18, 12, 10, 8, 9, 11, 6, 7, 13},
    {StorageBus::SdMmc1Bit, 39, 38, 40, -1},
    SensorModel::OV2640,
    true};

static const BoardProfile kAiThinker = {
    "AI-Thinker ESP32-CAM",
    {32, -1, 0, 26, 27, 35, 34, 39, 36, 21, 19, 18, 5, 25, 23, 22},
    {StorageBus::SdMmc1Bit, 14, 15, 2, -1},
    SensorModel::OV2640,
    true};

static const BoardProfile kXiao = {
    "Seeed Studio XIAO ESP32-S3 Sense",
    {-1, -1, 10, 40, 39, 48, 11, 12, 14, 16, 18, 17, 15, 38, 47, 13},
    {StorageBus::Spi, 7, 9, 8, 21},
    SensorModel::OV3660,
    true};

static const SensorCapabilities kUnknownCapabilities = {SensorModel::Unknown,
                                                        0,
                                                        0,
                                                        FrameSize::R96x96,
                                                        FrameSize::VGA,
                                                        0,
                                                        0,
                                                        0,
                                                        0,
                                                        false,
                                                        false,
                                                        false};
static const SensorCapabilities kOv2640Capabilities = {SensorModel::OV2640,
                                                       1600,
                                                       1200,
                                                       FrameSize::R96x96,
                                                       FrameSize::UXGA,
                                                       0x00003FFF,
                                                       0x00003FFF,
                                                       0x00003FFF,
                                                       0,
                                                       true,
                                                       false,
                                                       false};
static const SensorCapabilities kOv3660Capabilities = {SensorModel::OV3660,
                                                       2048,
                                                       1536,
                                                       FrameSize::QQVGA,
                                                       FrameSize::QXGA,
                                                       0x0003FFFE,
                                                       0x0003FFFE,
                                                       0x000187FE,
                                                       0,
                                                       false,
                                                       true,
                                                       true};
static const SensorCapabilities kOv5640Capabilities = {SensorModel::OV5640,
                                                       2592,
                                                       1944,
                                                       FrameSize::R96x96,
                                                       FrameSize::QSXGA,
                                                       0x003FFFFF,
                                                       0x003FFFFF,
                                                       0x003FFFFF,
                                                       0,
                                                       true,
                                                       true,
                                                       true};

const BoardProfile &BoardProfiles::Esp32S3CamN16R8() { return kS3Cam; }
const BoardProfile &BoardProfiles::AiThinkerEsp32Cam() { return kAiThinker; }
const BoardProfile &BoardProfiles::XiaoEsp32S3Sense() { return kXiao; }
const BoardProfile &BoardProfiles::Default() {
#if defined(ARDUINO_XIAO_ESP32S3)
  return kXiao;
#elif defined(CONFIG_IDF_TARGET_ESP32)
  return kAiThinker;
#else
  return kS3Cam;
#endif
}

Config::Config() { useBalanced(); }

Config Config::Eco() {
  Config c;
  c.useEco();
  return c;
}

Config Config::Balanced() {
  Config c;
  c.useBalanced();
  return c;
}

Config Config::Turbo() {
  Config c;
  c.useTurbo();
  return c;
}

Config &Config::useEco() {
  profile = PerformanceProfile::Eco;
  pixelFormat = PixelFormat::Jpeg;
  frameSize = FrameSize::QVGA;
  jpegQuality = 16;
  frameBuffers = 1;
  bufferLocation = BufferLocation::Psram;
  grabMode = GrabMode::WhenEmpty;
  xclkHz = 10000000;
  psramDma = false;
  validateSensor = true;
  return *this;
}

Config &Config::useBalanced() {
  profile = PerformanceProfile::Balanced;
  pixelFormat = PixelFormat::Jpeg;
  frameSize = FrameSize::VGA;
  jpegQuality = 12;
  frameBuffers = 2;
  bufferLocation = BufferLocation::Psram;
  grabMode = GrabMode::Latest;
  xclkHz = 20000000;
  psramDma = false;
  validateSensor = true;
  return *this;
}

Config &Config::useTurbo() {
  profile = PerformanceProfile::Turbo;
  pixelFormat = PixelFormat::Jpeg;
  frameSize = FrameSize::VGA;
  jpegQuality = 14;
  frameBuffers = 3;
  bufferLocation = BufferLocation::Psram;
  grabMode = GrabMode::Latest;
  xclkHz = 20000000;
  psramDma = true;
  validateSensor = true;
  return *this;
}

pixformat_t nativePixelFormat(PixelFormat format) {
  switch (format) {
  case PixelFormat::Jpeg:
    return PIXFORMAT_JPEG;
  case PixelFormat::Grayscale:
    return PIXFORMAT_GRAYSCALE;
  case PixelFormat::RGB565:
    return PIXFORMAT_RGB565;
  case PixelFormat::YUV422:
    return PIXFORMAT_YUV422;
  case PixelFormat::Raw:
    return PIXFORMAT_RAW;
#ifdef PIXFORMAT_RGB888
  case PixelFormat::RGB888:
    return PIXFORMAT_RGB888;
#else
  case PixelFormat::RGB888:
    return PIXFORMAT_RGB565;
#endif
  }
  return PIXFORMAT_JPEG;
}

framesize_t nativeFrameSize(FrameSize size) {
  static const framesize_t values[] = {
      FRAMESIZE_96X96,   FRAMESIZE_QQVGA, FRAMESIZE_QCIF, FRAMESIZE_HQVGA,
      FRAMESIZE_240X240, FRAMESIZE_QVGA,  FRAMESIZE_CIF,  FRAMESIZE_HVGA,
      FRAMESIZE_VGA,     FRAMESIZE_SVGA,  FRAMESIZE_XGA,  FRAMESIZE_HD,
      FRAMESIZE_SXGA,    FRAMESIZE_UXGA,  FRAMESIZE_FHD,  FRAMESIZE_P_HD,
      FRAMESIZE_P_3MP,   FRAMESIZE_QXGA,  FRAMESIZE_QHD,  FRAMESIZE_WQXGA,
      FRAMESIZE_P_FHD,   FRAMESIZE_QSXGA};
  const size_t index = static_cast<size_t>(size);
  return index < (sizeof(values) / sizeof(values[0])) ? values[index]
                                                      : FRAMESIZE_VGA;
}

SensorModel identifySensor(const sensor_id_t &id) {
  switch (id.PID) {
  case OV2640_PID:
    return SensorModel::OV2640;
  case OV3660_PID:
    return SensorModel::OV3660;
  case OV5640_PID:
    return SensorModel::OV5640;
  default:
    return id.PID ? SensorModel::Other : SensorModel::Unknown;
  }
}

const char *sensorName(SensorModel model) {
  switch (model) {
  case SensorModel::OV2640:
    return "OV2640";
  case SensorModel::OV3660:
    return "OV3660";
  case SensorModel::OV5640:
    return "OV5640";
  case SensorModel::Other:
    return "other";
  default:
    return "unknown";
  }
}

const SensorCapabilities &sensorCapabilities(SensorModel model) {
  switch (model) {
  case SensorModel::OV2640:
    return kOv2640Capabilities;
  case SensorModel::OV3660:
    return kOv3660Capabilities;
  case SensorModel::OV5640:
    return kOv5640Capabilities;
  default:
    return kUnknownCapabilities;
  }
}

bool supports(const SensorCapabilities &capability, PixelFormat format,
              FrameSize size) {
  if (size < capability.minimumFrameSize || size > capability.maximumFrameSize)
    return false;
  uint32_t frameSizes = 0;
  switch (format) {
  case PixelFormat::Jpeg:
    frameSizes = capability.jpegFrameSizes;
    break;
  case PixelFormat::Grayscale:
    frameSizes = capability.grayscaleFrameSizes;
    break;
  case PixelFormat::RGB565:
  case PixelFormat::YUV422:
  case PixelFormat::RGB888:
    frameSizes = capability.rgbFrameSizes;
    break;
  case PixelFormat::Raw:
    frameSizes = capability.rawFrameSizes;
    break;
  }
  return (frameSizes & (1UL << static_cast<uint8_t>(size))) != 0;
}

} // namespace NiusCam
