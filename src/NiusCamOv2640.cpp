#ifdef NIUSCAM_OV2640_IMPLEMENTATION

#include "NiusCamOv2640.h"

namespace NiusCam {

// Espressif's OV2640 native register API encodes the sensor bank in bit 8.
static const uint16_t kOv2640ClockDivider = 0x0111;
static const uint16_t kOv2640CommonControl6 = 0x010f;
static const uint16_t kOv2640CommonControl1 = 0x0103;

NIUSCAM_OPTIONAL_INLINE Ov2640Controls::Ov2640Controls()
    : camera_(nullptr), sensor_(nullptr), originalClockDivider_(0),
      originalCommonControl6_(0), originalCommonControl1_(0),
      initialized_(false) {}

NIUSCAM_OPTIONAL_INLINE Result Ov2640Controls::begin(Camera &camera) {
  end();
  if (!camera.isReady())
    return Result(Error::InvalidState);
  if (camera.diagnostics().sensor != SensorModel::OV2640)
    return Result(Error::Unsupported);
  if (camera.config().xclkHz != 24000000)
    return Result(Error::InvalidArgument);
  sensor_t *sensor = camera.nativeSensor();
  if (!sensor || !sensor->get_reg || !sensor->set_reg)
    return Result(Error::Unsupported);
  camera_ = &camera;
  sensor_ = sensor;
  Result result = read(kOv2640ClockDivider, originalClockDivider_);
  if (result)
    result = read(kOv2640CommonControl6, originalCommonControl6_);
  if (result)
    result = read(kOv2640CommonControl1, originalCommonControl1_);
  if (!result) {
    end();
    return result;
  }
  initialized_ = true;
  return Result();
}

NIUSCAM_OPTIONAL_INLINE void Ov2640Controls::end() {
  camera_ = nullptr;
  sensor_ = nullptr;
  initialized_ = false;
}

NIUSCAM_OPTIONAL_INLINE bool Ov2640Controls::available() const {
  return initialized_ && camera_ && camera_->isReady() &&
         camera_->nativeSensor() == sensor_;
}

NIUSCAM_OPTIONAL_INLINE Result Ov2640Controls::automaticFrameRate60Hz() {
  // OmniVision application note: 15 fps down to 3.75 fps at 24 MHz.
  return apply(0x01, 0x4b, 0x8f);
}

NIUSCAM_OPTIONAL_INLINE Result Ov2640Controls::automaticFrameRate50Hz() {
  // OmniVision application note: 25 fps down to 3.125 fps at 24 MHz.
  return apply(0x00, 0x4b, 0xcf);
}

NIUSCAM_OPTIONAL_INLINE Result Ov2640Controls::restoreTiming() {
  if (!available())
    return Result(Error::InvalidState);
  return apply(originalClockDivider_, originalCommonControl6_,
               originalCommonControl1_);
}

NIUSCAM_OPTIONAL_INLINE Result
Ov2640Controls::apply(uint8_t clockDivider, uint8_t commonControl6,
                     uint8_t commonControl1) {
  if (!available())
    return Result(Error::InvalidState);
  Result result = write(kOv2640ClockDivider, clockDivider);
  if (result)
    result = write(kOv2640CommonControl6, commonControl6);
  if (result)
    result = write(kOv2640CommonControl1, commonControl1);
  return result;
}

NIUSCAM_OPTIONAL_INLINE Result Ov2640Controls::read(uint16_t address,
                                                    uint8_t &value) const {
  const int result = sensor_->get_reg(sensor_, address, 0xff);
  if (result < 0)
    return Result(Error::NativeError, ESP_FAIL);
  value = result;
  return Result();
}

NIUSCAM_OPTIONAL_INLINE Result Ov2640Controls::write(uint16_t address,
                                                     uint8_t value) const {
  return sensor_->set_reg(sensor_, address, 0xff, value) == 0
             ? Result()
             : Result(Error::NativeError, ESP_FAIL);
}

} // namespace NiusCam

#endif // NIUSCAM_OV2640_IMPLEMENTATION
