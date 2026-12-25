#pragma once
#include <stdint.h>
#include <math.h>

struct Zone {
  const char *name;
  uint8_t relay;
  uint64_t rom;
  float target, offset;
  bool demand;
  unsigned valid;

  void update(float raw) {
    float t = raw + offset;
    if (!(raw >= -10 && raw <= 50 && t >= -10 && t <= 50)) {
      valid = 0;
      demand = false;
      return;
    }
    if (valid < 2)
      ++valid;
    if (valid < 2 || t >= target + 0.5f)
      demand = false;
    else if (t <= target - 0.5f)
      demand = true;
  }
};

constexpr unsigned N = 5;
constexpr uint32_t MAX_AGE = 25000;
inline bool targetOK(float t) { return t >= 7 && t <= 28; }
inline bool offsetOK(float v) { return v >= -3 && v <= 3; }
