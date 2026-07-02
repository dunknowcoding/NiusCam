#pragma once

#include "NiusCam.h"

namespace NiusCam {

enum class AutofocusMode : uint8_t { Continuous, SingleShot };

struct AutofocusStatus {
  bool initialized;
  bool focused;
  bool busy;
  uint8_t nativeStatus;
};

class Autofocus {
public:
  Autofocus();
  Autofocus(const Autofocus &) = delete;
  Autofocus &operator=(const Autofocus &) = delete;

  Result begin(Camera &camera,
               AutofocusMode mode = AutofocusMode::Continuous,
               uint32_t timeoutMs = 3000);
  void end();
  bool available() const;
  AutofocusMode mode() const { return mode_; }
  Result setMode(AutofocusMode mode);
  Result trigger();
  Result status(AutofocusStatus &status) const;
  Result wait(AutofocusStatus &status, uint32_t timeoutMs = 0) const;

private:
  Result loadFirmware();
  Result start(bool continuous);
  Result writeRegister(uint16_t address, uint8_t value) const;
  Result readRegister(uint16_t address, uint8_t &value) const;
  Result waitForRegister(uint16_t address, uint8_t value,
                         uint32_t timeoutMs) const;

  Camera *camera_;
  sensor_t *sensor_;
  AutofocusMode mode_;
  uint32_t timeoutMs_;
  bool initialized_;
  bool bundledDriver_;
};

} // namespace NiusCam

#define NIUSCAM_AUTOFOCUS_IMPLEMENTATION
#define NIUSCAM_OPTIONAL_INLINE inline
#include "NiusCamAutofocus.cpp"
#undef NIUSCAM_OPTIONAL_INLINE
#undef NIUSCAM_AUTOFOCUS_IMPLEMENTATION
