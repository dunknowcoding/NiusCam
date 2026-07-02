#pragma once

#include "NiusCam.h"

namespace NiusCam {

class Ov2640Controls {
public:
  Ov2640Controls();
  Ov2640Controls(const Ov2640Controls &) = delete;
  Ov2640Controls &operator=(const Ov2640Controls &) = delete;

  Result begin(Camera &camera);
  void end();
  bool available() const;
  Result automaticFrameRate60Hz();
  Result automaticFrameRate50Hz();
  Result restoreTiming();

private:
  Result apply(uint8_t clockDivider, uint8_t commonControl6,
               uint8_t commonControl1);
  Result read(uint16_t address, uint8_t &value) const;
  Result write(uint16_t address, uint8_t value) const;

  Camera *camera_;
  sensor_t *sensor_;
  uint8_t originalClockDivider_;
  uint8_t originalCommonControl6_;
  uint8_t originalCommonControl1_;
  bool initialized_;
};

} // namespace NiusCam

#define NIUSCAM_OV2640_IMPLEMENTATION
#define NIUSCAM_OPTIONAL_INLINE inline
#include "NiusCamOv2640.cpp"
#undef NIUSCAM_OPTIONAL_INLINE
#undef NIUSCAM_OV2640_IMPLEMENTATION
