#pragma once
#include "controller.h"
#include <cmath>

namespace floorctrl {
constexpr unsigned weekHours = 7 * 24;

inline bool showDemo(const Controller &s, bool requested) {
  if (!requested || s.armed || s.batch.found || s.batch.extra)
    return false;
  for (auto id : s.cfg.rom)
    if (id)
      return false;
  return true;
}

constexpr float demoBase[N] = {21.2f, 20.4f, 22.0f, 19.8f, 21.6f};
inline float demoTemperature(unsigned zone, float hour) {
  const float phase = hour + zone * 2.4f;
  return demoBase[zone] + 0.54f * sinf(phase * 0.2617994f) + 0.32f * sinf(phase * 0.081f + zone) +
         0.12f * cosf(phase * 0.73f);
}

} // namespace floorctrl
