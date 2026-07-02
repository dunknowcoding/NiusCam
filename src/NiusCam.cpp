#include "NiusCam.h"

#include <driver/gpio.h>
#include <esp_arduino_version.h>
#include <esp_heap_caps.h>

namespace NiusCam {

static Result fromNative(esp_err_t code, Error fallback = Error::NativeError) {
  if (code == ESP_OK)
    return Result();
  if (code == ESP_ERR_NO_MEM)
    return Result(Error::NoMemory, code);
  if (code == ESP_ERR_INVALID_ARG)
    return Result(Error::InvalidArgument, code);
  if (code == ESP_ERR_INVALID_STATE)
    return Result(Error::InvalidState, code);
  if (code == ESP_ERR_NOT_SUPPORTED || code == ESP_ERR_CAMERA_NOT_SUPPORTED)
    return Result(Error::Unsupported, code);
  if (code == ESP_ERR_CAMERA_NOT_DETECTED)
    return Result(Error::CameraNotFound, code);
  return Result(fallback, code);
}

static bool validConfig(const Config &config) {
  return static_cast<uint8_t>(config.pixelFormat) <=
             static_cast<uint8_t>(PixelFormat::RGB888) &&
         static_cast<uint8_t>(config.frameSize) <=
             static_cast<uint8_t>(FrameSize::QSXGA) &&
         static_cast<uint8_t>(config.bufferLocation) <=
             static_cast<uint8_t>(BufferLocation::Dram) &&
         static_cast<uint8_t>(config.grabMode) <=
             static_cast<uint8_t>(GrabMode::Latest) &&
         static_cast<uint8_t>(config.dmaMode) <=
             static_cast<uint8_t>(DmaMode::Direct) &&
         config.jpegQuality <= 63 && config.frameBuffers > 0 &&
         config.xclkHz >= 1000000 && config.xclkHz <= 40000000;
}

Frame::Frame() : frame_(nullptr) {}
Frame::Frame(camera_fb_t *frame) : frame_(frame) {}
Frame::~Frame() { release(); }
Frame::Frame(Frame &&other) noexcept : frame_(other.frame_) {
  other.frame_ = nullptr;
}
Frame &Frame::operator=(Frame &&other) noexcept {
  if (this != &other) {
    release();
    frame_ = other.frame_;
    other.frame_ = nullptr;
  }
  return *this;
}
uint64_t Frame::timestampUs() const {
  return frame_ ? static_cast<uint64_t>(frame_->timestamp.tv_sec) * 1000000ULL +
                      frame_->timestamp.tv_usec
                : 0;
}
void Frame::release() {
  if (frame_) {
    esp_camera_fb_return(frame_);
    frame_ = nullptr;
  }
}

Result SensorControls::invoke(int (*operation)(sensor_t *, int), int value) {
  if (!sensor_)
    return Result(Error::InvalidState);
  if (!operation)
    return Result(Error::Unsupported);
  return operation(sensor_, value) == 0 ? Result()
                                        : Result(Error::NativeError, ESP_FAIL);
}
Result SensorControls::invoke(int (*operation)(sensor_t *, framesize_t),
                              framesize_t value) {
  if (!sensor_)
    return Result(Error::InvalidState);
  if (!operation)
    return Result(Error::Unsupported);
  return operation(sensor_, value) == 0 ? Result()
                                        : Result(Error::NativeError, ESP_FAIL);
}
Result SensorControls::invoke(int (*operation)(sensor_t *, pixformat_t),
                              pixformat_t value) {
  if (!sensor_)
    return Result(Error::InvalidState);
  if (!operation)
    return Result(Error::Unsupported);
  return operation(sensor_, value) == 0 ? Result()
                                        : Result(Error::NativeError, ESP_FAIL);
}
Result SensorControls::invoke(int (*operation)(sensor_t *, gainceiling_t),
                              gainceiling_t value) {
  if (!sensor_)
    return Result(Error::InvalidState);
  if (!operation)
    return Result(Error::Unsupported);
  return operation(sensor_, value) == 0 ? Result()
                                        : Result(Error::NativeError, ESP_FAIL);
}
Result SensorControls::frameSize(FrameSize v) {
  if (static_cast<uint8_t>(v) > static_cast<uint8_t>(FrameSize::QSXGA))
    return Result(Error::InvalidArgument);
  return invoke(sensor_ ? sensor_->set_framesize : nullptr, nativeFrameSize(v));
}
Result SensorControls::pixelFormat(PixelFormat v) {
  if (static_cast<uint8_t>(v) > static_cast<uint8_t>(PixelFormat::RGB888))
    return Result(Error::InvalidArgument);
  return invoke(sensor_ ? sensor_->set_pixformat : nullptr,
                nativePixelFormat(v));
}
Result SensorControls::jpegQuality(uint8_t v) {
  return v <= 63 ? invoke(sensor_ ? sensor_->set_quality : nullptr, v)
                 : Result(Error::InvalidArgument);
}
Result SensorControls::brightness(int8_t v) {
  return (v >= -2 && v <= 2)
             ? invoke(sensor_ ? sensor_->set_brightness : nullptr, v)
             : Result(Error::InvalidArgument);
}
Result SensorControls::contrast(int8_t v) {
  return (v >= -2 && v <= 2)
             ? invoke(sensor_ ? sensor_->set_contrast : nullptr, v)
             : Result(Error::InvalidArgument);
}
Result SensorControls::saturation(int8_t v) {
  return (v >= -2 && v <= 2)
             ? invoke(sensor_ ? sensor_->set_saturation : nullptr, v)
             : Result(Error::InvalidArgument);
}
Result SensorControls::sharpness(int8_t v) {
  return (v >= -3 && v <= 3)
             ? invoke(sensor_ ? sensor_->set_sharpness : nullptr, v)
             : Result(Error::InvalidArgument);
}
Result SensorControls::denoise(uint8_t v) {
  return v <= 8 ? invoke(sensor_ ? sensor_->set_denoise : nullptr, v)
                : Result(Error::InvalidArgument);
}
Result SensorControls::automaticExposure(bool v) {
  return invoke(sensor_ ? sensor_->set_exposure_ctrl : nullptr, v);
}
Result SensorControls::dspAutomaticExposure(bool v) {
  return invoke(sensor_ ? sensor_->set_aec2 : nullptr, v);
}
Result SensorControls::exposureValue(uint16_t v) {
  return v <= 1200 ? invoke(sensor_ ? sensor_->set_aec_value : nullptr, v)
                   : Result(Error::InvalidArgument);
}
Result SensorControls::exposureLevel(int8_t v) {
  return (v >= -2 && v <= 2)
             ? invoke(sensor_ ? sensor_->set_ae_level : nullptr, v)
             : Result(Error::InvalidArgument);
}
Result SensorControls::automaticGain(bool v) {
  return invoke(sensor_ ? sensor_->set_gain_ctrl : nullptr, v);
}
Result SensorControls::gain(uint8_t v) {
  return v <= 30 ? invoke(sensor_ ? sensor_->set_agc_gain : nullptr, v)
                 : Result(Error::InvalidArgument);
}
Result SensorControls::gainCeiling(GainCeiling v) {
  if (static_cast<uint8_t>(v) > static_cast<uint8_t>(GainCeiling::X128))
    return Result(Error::InvalidArgument);
  return invoke(sensor_ ? sensor_->set_gainceiling : nullptr,
                static_cast<gainceiling_t>(v));
}
Result SensorControls::automaticWhiteBalance(bool v) {
  return invoke(sensor_ ? sensor_->set_whitebal : nullptr, v);
}
Result SensorControls::whiteBalanceGain(bool v) {
  return invoke(sensor_ ? sensor_->set_awb_gain : nullptr, v);
}
Result SensorControls::whiteBalanceMode(WhiteBalanceMode v) {
  if (static_cast<uint8_t>(v) > static_cast<uint8_t>(WhiteBalanceMode::Home))
    return Result(Error::InvalidArgument);
  return invoke(sensor_ ? sensor_->set_wb_mode : nullptr, static_cast<int>(v));
}
Result SensorControls::horizontalMirror(bool v) {
  return invoke(sensor_ ? sensor_->set_hmirror : nullptr, v);
}
Result SensorControls::verticalFlip(bool v) {
  return invoke(sensor_ ? sensor_->set_vflip : nullptr, v);
}
Result SensorControls::testPattern(bool v) {
  return invoke(sensor_ ? sensor_->set_colorbar : nullptr, v);
}
Result SensorControls::lensCorrection(bool v) {
  return invoke(sensor_ ? sensor_->set_lenc : nullptr, v);
}
Result SensorControls::rawGamma(bool v) {
  return invoke(sensor_ ? sensor_->set_raw_gma : nullptr, v);
}
Result SensorControls::badPixelCorrection(bool v) {
  return invoke(sensor_ ? sensor_->set_bpc : nullptr, v);
}
Result SensorControls::whitePixelCorrection(bool v) {
  return invoke(sensor_ ? sensor_->set_wpc : nullptr, v);
}
Result SensorControls::downsize(bool v) {
  return invoke(sensor_ ? sensor_->set_dcw : nullptr, v);
}
Result SensorControls::specialEffect(SpecialEffect v) {
  if (static_cast<uint8_t>(v) > static_cast<uint8_t>(SpecialEffect::Sepia))
    return Result(Error::InvalidArgument);
  return invoke(sensor_ ? sensor_->set_special_effect : nullptr,
                static_cast<int>(v));
}

Result SensorControls::reset() {
  if (!sensor_)
    return Result(Error::InvalidState);
  if (!sensor_->reset)
    return Result(Error::Unsupported);
  return sensor_->reset(sensor_) == 0 ? Result()
                                      : Result(Error::NativeError, ESP_FAIL);
}

Camera::Camera()
    : board_(nullptr), config_(Config::Balanced()), initialized_(false),
      psramDmaEnabled_(false), powerState_(PowerState::DriverOff) {}
Camera::~Camera() { end(); }

bool Camera::directDmaRequested() const {
  return config_.dmaMode == DmaMode::Direct || config_.psramDma;
}

Result Camera::begin(const Config &config) {
  return begin(BoardProfiles::Default(), config);
}

camera_config_t Camera::nativeConfig() const {
  camera_config_t native = {};
  const CameraPins &p = board_->camera;
  native.pin_pwdn = p.pwdn;
  native.pin_reset = p.reset;
  native.pin_xclk = p.xclk;
  native.pin_sccb_sda = p.sda;
  native.pin_sccb_scl = p.scl;
  native.pin_d7 = p.d7;
  native.pin_d6 = p.d6;
  native.pin_d5 = p.d5;
  native.pin_d4 = p.d4;
  native.pin_d3 = p.d3;
  native.pin_d2 = p.d2;
  native.pin_d1 = p.d1;
  native.pin_d0 = p.d0;
  native.pin_vsync = p.vsync;
  native.pin_href = p.href;
  native.pin_pclk = p.pclk;
  native.xclk_freq_hz = config_.xclkHz;
  native.ledc_timer = LEDC_TIMER_0;
  native.ledc_channel = LEDC_CHANNEL_0;
  native.pixel_format = nativePixelFormat(config_.pixelFormat);
  native.frame_size = nativeFrameSize(config_.frameSize);
  native.jpeg_quality = config_.jpegQuality;
  native.fb_count = config_.frameBuffers;
  native.fb_location = config_.bufferLocation == BufferLocation::Psram
                           ? CAMERA_FB_IN_PSRAM
                           : CAMERA_FB_IN_DRAM;
  native.grab_mode = config_.grabMode == GrabMode::Latest
                         ? CAMERA_GRAB_LATEST
                         : CAMERA_GRAB_WHEN_EMPTY;
  native.sccb_i2c_port = -1;
  return native;
}

Result Camera::begin(const BoardProfile &board, const Config &config) {
  if (initialized_)
    return Result(Error::InvalidState);
  if (!validConfig(config))
    return Result(Error::InvalidArgument);
  if (board.expectedSensor != SensorModel::Unknown &&
      !supports(sensorCapabilities(board.expectedSensor), config.pixelFormat,
                config.frameSize))
    return Result(Error::Unsupported);
  board_ = &board;
  config_ = config;
  return initialize();
}

Result Camera::initialize() {
  if (!board_)
    return Result(Error::InvalidState);
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 3, 0) &&              \
    (CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3)
  if (!directDmaRequested())
    esp_camera_set_psram_mode(false);
#endif
  camera_config_t native = nativeConfig();
  Result result(Error::NativeError);
  for (uint8_t attempt = 0; attempt < 3; ++attempt) {
    if (board_->camera.pwdn >= 0) {
      gpio_set_direction(static_cast<gpio_num_t>(board_->camera.pwdn),
                         GPIO_MODE_OUTPUT);
      gpio_set_level(static_cast<gpio_num_t>(board_->camera.pwdn), 1);
      delay(50);
      gpio_set_level(static_cast<gpio_num_t>(board_->camera.pwdn), 0);
      delay(50);
    }
    result = fromNative(esp_camera_init(&native));
    if (result)
      break;
    if (result.error != Error::CameraNotFound &&
        result.error != Error::Unsupported &&
        result.error != Error::NativeError)
      break;
    delay(25);
  }
  if (!result) {
    initialized_ = false;
    return result;
  }
  initialized_ = true;
  psramDmaEnabled_ = false;
  powerState_ = PowerState::Active;
  sensor_t *detected = esp_camera_sensor_get();
  if (!detected) {
    end();
    return Result(Error::CameraNotFound);
  }
  const SensorModel model = identifySensor(detected->id);
  if (config_.validateSensor &&
      board_->expectedSensor != SensorModel::Unknown &&
      model != board_->expectedSensor) {
    end();
    return Result(Error::SensorMismatch);
  }
  if (!supports(sensorCapabilities(model), config_.pixelFormat,
                config_.frameSize)) {
    end();
    return Result(Error::Unsupported);
  }
  if (directDmaRequested()) {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 3, 0) &&              \
    (CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3)
    if (config_.bufferLocation != BufferLocation::Psram ||
        !sensorCapabilities(model).psramDma ||
        (model == SensorModel::OV5640 &&
         (config_.pixelFormat != PixelFormat::Jpeg ||
          config_.frameSize != FrameSize::QSXGA ||
          config_.jpegQuality < 16 || config_.frameBuffers < 2 ||
          config_.grabMode != GrabMode::Latest ||
          config_.xclkHz != 20000000))) {
      end();
      return Result(Error::Unsupported);
    }
    const esp_err_t dma = esp_camera_set_psram_mode(true);
    if (dma != ESP_OK) {
      end();
      return fromNative(dma);
    }
    // Direct mode can discard the first frame while its GDMA descriptor ring
    // synchronizes with VSYNC. Validate activation here so begin() never
    // reports a backend that only fails later in capture().
    camera_fb_t *probe = nullptr;
    for (uint8_t attempt = 0; attempt < 4 && !probe; ++attempt)
      probe = esp_camera_fb_get();
    if (!probe) {
      end();
      return Result(Error::CaptureFailed, ESP_ERR_TIMEOUT);
    }
    esp_camera_fb_return(probe);
    psramDmaEnabled_ = true;
#else
    end();
    return Result(Error::Unsupported);
#endif
  }
  return Result();
}

void Camera::end() {
  if (initialized_) {
    esp_camera_deinit();
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 3, 0) &&              \
    (CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3)
  // The bundled driver stores this setting globally, not per camera. Its
  // setter updates the flag even with no active camera, then reports invalid
  // state. Reset it after teardown so the next Camera starts in staged mode.
  esp_camera_set_psram_mode(false);
#endif
  }
  initialized_ = false;
  psramDmaEnabled_ = false;
  powerState_ = PowerState::DriverOff;
}

Frame Camera::capture() {
  if (!initialized_)
    return Frame();
  camera_fb_t *frame = esp_camera_fb_get();
  if (!frame) {
    delay(1);
    frame = esp_camera_fb_get();
  }
  return Frame(frame);
}

Result Camera::reconfigure(const Config &config) {
  if (!board_)
    return Result(Error::InvalidState);
  if (!validConfig(config))
    return Result(Error::InvalidArgument);
  if (board_->expectedSensor != SensorModel::Unknown &&
      !supports(sensorCapabilities(board_->expectedSensor), config.pixelFormat,
                config.frameSize))
    return Result(Error::Unsupported);
  const bool wasRunning = initialized_;
  const Config previous = config_;
  if (wasRunning)
    end();
  config_ = config;
  Result result = initialize();
  if (!result && wasRunning) {
    config_ = previous;
    initialize();
  }
  return result;
}

Result Camera::recover() {
  if (!board_)
    return Result(Error::InvalidState);
  end();
  delay(10);
  return initialize();
}

const SensorCapabilities &Camera::capabilities() const {
  SensorModel model = SensorModel::Unknown;
  if (initialized_) {
    sensor_t *sensor = esp_camera_sensor_get();
    if (sensor)
      model = identifySensor(sensor->id);
  }
  return sensorCapabilities(model);
}

Result Camera::suspend(PowerState state) {
  if (!board_)
    return Result(Error::InvalidState);
  if (state == PowerState::Active)
    return resume();
  if (state == PowerState::BoardPowerDown && board_->camera.pwdn < 0)
    return Result(Error::Unsupported);
  end();
  if (state == PowerState::BoardPowerDown) {
    gpio_set_direction(static_cast<gpio_num_t>(board_->camera.pwdn),
                       GPIO_MODE_OUTPUT);
    gpio_set_level(static_cast<gpio_num_t>(board_->camera.pwdn), 1);
  }
  powerState_ = state;
  return Result();
}

Result Camera::resume() {
  if (!board_)
    return Result(Error::InvalidState);
  if (initialized_)
    return Result();
  return initialize();
}

Diagnostics Camera::diagnostics() const {
  Diagnostics d = {};
  d.initialized = initialized_;
  d.psramAvailable = psramFound();
  d.psramDmaRequested = directDmaRequested();
  d.psramDmaEnabled = psramDmaEnabled_;
  d.dmaModeRequested = directDmaRequested() ? DmaMode::Direct
                                            : DmaMode::Staged;
  d.dmaModeActive = psramDmaEnabled_ ? DmaMode::Direct : DmaMode::Staged;
  d.powerState = powerState_;
  d.freeHeap = ESP.getFreeHeap();
  d.freePsram = ESP.getFreePsram();
  if (initialized_) {
    sensor_t *s = esp_camera_sensor_get();
    if (s) {
      d.sensor = identifySensor(s->id);
      d.sensorPid = s->id.PID;
    }
  }
  return d;
}

} // namespace NiusCam
