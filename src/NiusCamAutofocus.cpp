#ifdef NIUSCAM_AUTOFOCUS_IMPLEMENTATION

#include "NiusCamAutofocus.h"
#include "detail/NiusCamOv5640AfFirmware.h"

#if defined(__has_include)
#if __has_include(<esp_camera_af.h>)
#include <esp_camera_af.h>
#define NIUSCAM_HAS_BUNDLED_AF_API 1
#endif
#endif

#ifndef NIUSCAM_HAS_BUNDLED_AF_API
#define NIUSCAM_HAS_BUNDLED_AF_API 0
#endif

namespace NiusCam {

static const uint16_t kAfCommand = 0x3022;
static const uint16_t kAfAcknowledge = 0x3023;
static const uint16_t kAfParameter0 = 0x3024;
static const uint16_t kAfParameter1 = 0x3025;
static const uint16_t kAfParameter2 = 0x3026;
static const uint16_t kAfParameter3 = 0x3027;
static const uint16_t kAfParameter4 = 0x3028;
static const uint16_t kAfStatus = 0x3029;
static const uint8_t kAfSingle = 0x03;
static const uint8_t kAfContinuous = 0x04;
static const uint8_t kAfIdle = 0x70;
static const uint8_t kAfFocused = 0x10;

static Result autofocusNativeResult(esp_err_t error) {
  if (error == ESP_OK)
    return Result();
  if (error == ESP_ERR_INVALID_ARG)
    return Result(Error::InvalidArgument, error);
  if (error == ESP_ERR_INVALID_STATE)
    return Result(Error::InvalidState, error);
  if (error == ESP_ERR_NOT_SUPPORTED)
    return Result(Error::Unsupported, error);
  if (error == ESP_ERR_TIMEOUT)
    return Result(Error::Timeout, error);
  return Result(Error::NativeError, error);
}

NIUSCAM_OPTIONAL_INLINE Autofocus::Autofocus()
    : camera_(nullptr), sensor_(nullptr),
      mode_(AutofocusMode::Continuous), timeoutMs_(3000), initialized_(false),
      bundledDriver_(false) {}

NIUSCAM_OPTIONAL_INLINE Result Autofocus::begin(Camera &camera,
                                                AutofocusMode mode,
                                                uint32_t timeoutMs) {
  end();
  if (!camera.isReady() || timeoutMs < 100 || timeoutMs > 60000)
    return Result(Error::InvalidArgument);
  Diagnostics diagnostics = camera.diagnostics();
  if (diagnostics.sensor != SensorModel::OV5640)
    return Result(Error::Unsupported);
  sensor_t *sensor = camera.nativeSensor();
  if (!sensor || !sensor->get_reg || !sensor->set_reg)
    return Result(Error::Unsupported);

  camera_ = &camera;
  sensor_ = sensor;
  mode_ = mode;
  timeoutMs_ = timeoutMs;

#if NIUSCAM_HAS_BUNDLED_AF_API
  if (esp_camera_af_is_supported(sensor_)) {
    esp_camera_af_config_t config = {};
    config.mode = mode == AutofocusMode::Continuous
                      ? ESP_CAMERA_AF_MODE_AUTO
                      : ESP_CAMERA_AF_MODE_MANUAL;
    config.timeout_ms = timeoutMs_;
    Result result = autofocusNativeResult(esp_camera_af_init(sensor_, &config));
    if (!result) {
      end();
      return result;
    }
    bundledDriver_ = true;
    initialized_ = true;
    return Result();
  }
#endif

  Result result = loadFirmware();
  if (!result) {
    end();
    return result;
  }
  initialized_ = true;
  result = setMode(mode);
  if (!result)
    end();
  return result;
}

NIUSCAM_OPTIONAL_INLINE void Autofocus::end() {
  if (initialized_ && available()) {
#if NIUSCAM_HAS_BUNDLED_AF_API
    if (bundledDriver_)
      esp_camera_af_set_mode(sensor_, ESP_CAMERA_AF_MODE_MANUAL);
    else
#endif
      writeRegister(kAfCommand, 0x00);
  }
  camera_ = nullptr;
  sensor_ = nullptr;
  timeoutMs_ = 3000;
  initialized_ = false;
  bundledDriver_ = false;
}

NIUSCAM_OPTIONAL_INLINE bool Autofocus::available() const {
  return initialized_ && camera_ && camera_->isReady() &&
         camera_->nativeSensor() == sensor_;
}

NIUSCAM_OPTIONAL_INLINE Result
Autofocus::setMode(AutofocusMode mode) {
  if (!available())
    return Result(Error::InvalidState);
  mode_ = mode;
#if NIUSCAM_HAS_BUNDLED_AF_API
  if (bundledDriver_)
    return autofocusNativeResult(esp_camera_af_set_mode(
        sensor_, mode == AutofocusMode::Continuous
                     ? ESP_CAMERA_AF_MODE_AUTO
                     : ESP_CAMERA_AF_MODE_MANUAL));
#endif
  if (mode == AutofocusMode::Continuous)
    return start(true);
  return writeRegister(kAfCommand, 0x00);
}

NIUSCAM_OPTIONAL_INLINE Result Autofocus::trigger() {
  if (!available())
    return Result(Error::InvalidState);
#if NIUSCAM_HAS_BUNDLED_AF_API
  if (bundledDriver_)
    return autofocusNativeResult(esp_camera_af_trigger(sensor_));
#endif
  return start(false);
}

NIUSCAM_OPTIONAL_INLINE Result
Autofocus::status(AutofocusStatus &value) const {
  value = {initialized_, false, false, 0};
  if (!available())
    return Result(Error::InvalidState);
#if NIUSCAM_HAS_BUNDLED_AF_API
  if (bundledDriver_) {
    esp_camera_af_status_t native = {};
    Result result =
        autofocusNativeResult(esp_camera_af_get_status(sensor_, &native));
    if (!result)
      return result;
    value.focused = native.focused;
    value.busy = native.busy;
    value.nativeStatus = native.raw;
    return Result();
  }
#endif
  uint8_t raw = 0;
  Result result = readRegister(kAfStatus, raw);
  if (!result)
    return result;
  value.nativeStatus = raw;
  value.focused = raw == kAfFocused;
  value.busy = raw != kAfIdle && !value.focused;
  return Result();
}

NIUSCAM_OPTIONAL_INLINE Result
Autofocus::wait(AutofocusStatus &value, uint32_t timeoutMs) const {
  if (!available())
    return Result(Error::InvalidState);
  const uint32_t timeout = timeoutMs ? timeoutMs : timeoutMs_;
  if (timeout < 100 || timeout > 60000)
    return Result(Error::InvalidArgument);
#if NIUSCAM_HAS_BUNDLED_AF_API
  if (bundledDriver_) {
    esp_camera_af_status_t native = {};
    Result result =
        autofocusNativeResult(esp_camera_af_wait(sensor_, timeout, &native));
    value = {initialized_, native.focused, native.busy, native.raw};
    return result;
  }
#endif
  const uint32_t started = millis();
  while (true) {
    Result result = status(value);
    if (!result || !value.busy)
      return result;
    if (millis() - started > timeout)
      return Result(Error::Timeout, ESP_ERR_TIMEOUT);
    delay(5);
  }
}

NIUSCAM_OPTIONAL_INLINE Result Autofocus::writeRegister(uint16_t address,
                                                        uint8_t value) const {
  if (!sensor_ || !sensor_->set_reg)
    return Result(Error::InvalidState);
  return sensor_->set_reg(sensor_, address, 0xff, value) == 0
             ? Result()
             : Result(Error::NativeError, ESP_FAIL);
}

NIUSCAM_OPTIONAL_INLINE Result Autofocus::readRegister(uint16_t address,
                                                       uint8_t &value) const {
  if (!sensor_ || !sensor_->get_reg)
    return Result(Error::InvalidState);
  const int result = sensor_->get_reg(sensor_, address, 0xff);
  if (result < 0)
    return Result(Error::NativeError, ESP_FAIL);
  value = result;
  return Result();
}

NIUSCAM_OPTIONAL_INLINE Result
Autofocus::waitForRegister(uint16_t address, uint8_t value,
                           uint32_t timeoutMs) const {
  const uint32_t started = millis();
  while (true) {
    uint8_t current = 0;
    Result result = readRegister(address, current);
    if (!result)
      return result;
    if (current == value)
      return Result();
    if (millis() - started > timeoutMs)
      return Result(Error::Timeout, ESP_ERR_TIMEOUT);
    delay(5);
  }
}

NIUSCAM_OPTIONAL_INLINE Result Autofocus::loadFirmware() {
  Result result = writeRegister(0x3000, 0x20);
  if (!result)
    return result;
  uint16_t address = 0x8000;
  for (size_t index = 0; index < sizeof(kNiusCamOv5640AfFirmware); ++index) {
    result = writeRegister(address++, kNiusCamOv5640AfFirmware[index]);
    if (!result)
      return result;
    if ((index & 0x3f) == 0)
      delay(0);
  }

  const uint16_t registers[] = {kAfCommand,    kAfAcknowledge, kAfParameter0,
                                kAfParameter1, kAfParameter2,   kAfParameter3,
                                kAfParameter4};
  for (size_t index = 0; index < sizeof(registers) / sizeof(registers[0]);
       ++index) {
    result = writeRegister(registers[index], 0x00);
    if (!result)
      return result;
  }
  result = writeRegister(kAfStatus, 0x7f);
  if (!result)
    return result;
  result = writeRegister(0x3000, 0x00);
  if (!result)
    return result;
  return waitForRegister(kAfStatus, kAfIdle, timeoutMs_);
}

NIUSCAM_OPTIONAL_INLINE Result Autofocus::start(bool continuous) {
  Result result = writeRegister(kAfCommand, 0x01);
  if (!result)
    return result;
  result = writeRegister(kAfCommand, 0x08);
  if (!result)
    return result;
  result = waitForRegister(kAfAcknowledge, 0x00, timeoutMs_);
  if (!result)
    return result;
  result = writeRegister(kAfAcknowledge, 0x01);
  if (!result)
    return result;
  result =
      writeRegister(kAfCommand, continuous ? kAfContinuous : kAfSingle);
  if (!result)
    return result;
  return waitForRegister(kAfAcknowledge, 0x00, timeoutMs_);
}

} // namespace NiusCam

#endif // NIUSCAM_AUTOFOCUS_IMPLEMENTATION
