#pragma once

#include "NiusCamTypes.h"

namespace NiusCam {

class Frame {
public:
  Frame();
  ~Frame();
  Frame(Frame &&other) noexcept;
  Frame &operator=(Frame &&other) noexcept;
  Frame(const Frame &) = delete;
  Frame &operator=(const Frame &) = delete;

  explicit operator bool() const { return frame_ != nullptr; }
  const uint8_t *data() const { return frame_ ? frame_->buf : nullptr; }
  size_t size() const { return frame_ ? frame_->len : 0; }
  size_t width() const { return frame_ ? frame_->width : 0; }
  size_t height() const { return frame_ ? frame_->height : 0; }
  pixformat_t nativeFormat() const {
    return frame_ ? frame_->format : PIXFORMAT_JPEG;
  }
  uint64_t timestampUs() const;
  camera_fb_t *native() { return frame_; }
  const camera_fb_t *native() const { return frame_; }
  void release();

private:
  friend class Camera;
  explicit Frame(camera_fb_t *frame);
  camera_fb_t *frame_;
};

class SensorControls {
public:
  SensorControls() : sensor_(nullptr) {}
  explicit SensorControls(sensor_t *sensor) : sensor_(sensor) {}
  bool available() const { return sensor_ != nullptr; }
  sensor_t *native() { return sensor_; }
  const sensor_t *native() const { return sensor_; }

  Result frameSize(FrameSize value);
  Result pixelFormat(PixelFormat value);
  Result jpegQuality(uint8_t value);
  Result brightness(int8_t value);
  Result contrast(int8_t value);
  Result saturation(int8_t value);
  Result sharpness(int8_t value);
  Result denoise(uint8_t value);
  Result automaticExposure(bool enabled);
  Result dspAutomaticExposure(bool enabled);
  Result exposureValue(uint16_t value);
  Result exposureLevel(int8_t value);
  Result automaticGain(bool enabled);
  Result gain(uint8_t value);
  Result gainCeiling(GainCeiling value);
  Result automaticWhiteBalance(bool enabled);
  Result whiteBalanceGain(bool enabled);
  Result whiteBalanceMode(WhiteBalanceMode value);
  Result horizontalMirror(bool enabled);
  Result verticalFlip(bool enabled);
  Result testPattern(bool enabled);
  Result lensCorrection(bool enabled);
  Result rawGamma(bool enabled);
  Result badPixelCorrection(bool enabled);
  Result whitePixelCorrection(bool enabled);
  Result downsize(bool enabled);
  Result specialEffect(SpecialEffect value);
  Result reset();

private:
  Result invoke(int (*operation)(sensor_t *, int), int value);
  Result invoke(int (*operation)(sensor_t *, framesize_t), framesize_t value);
  Result invoke(int (*operation)(sensor_t *, pixformat_t), pixformat_t value);
  Result invoke(int (*operation)(sensor_t *, gainceiling_t),
                gainceiling_t value);
  sensor_t *sensor_;
};

class Camera {
public:
  Camera();
  ~Camera();
  Camera(const Camera &) = delete;
  Camera &operator=(const Camera &) = delete;

  Result begin(const Config &config = Config::Balanced());
  Result begin(const BoardProfile &board,
               const Config &config = Config::Balanced());
  void end();
  Frame capture();
  Result reconfigure(const Config &config);
  Result recover();
  Result suspend(PowerState state = PowerState::DriverOff);
  Result resume();
  bool isReady() const { return initialized_; }
  const BoardProfile *board() const { return board_; }
  const Config &config() const { return config_; }
  SensorControls sensor() {
    return SensorControls(initialized_ ? esp_camera_sensor_get() : nullptr);
  }
  sensor_t *nativeSensor() {
    return initialized_ ? esp_camera_sensor_get() : nullptr;
  }
  const SensorCapabilities &capabilities() const;
  Diagnostics diagnostics() const;

private:
  Result initialize();
  camera_config_t nativeConfig() const;
  bool directDmaRequested() const;
  const BoardProfile *board_;
  Config config_;
  bool initialized_;
  bool psramDmaEnabled_;
  PowerState powerState_;
};

} // namespace NiusCam
