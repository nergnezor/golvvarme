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
    if (valid < 2) ++valid;
    if (valid < 2 || t >= target + 0.5f) demand = false;
    else if (t <= target - 0.5f) demand = true;
  }
};

static Zone zones[] = {
#if __has_include("zones.local.h")
#include "zones.local.h"
#else
#include "zones.example.h"
#endif
};
static_assert(sizeof(zones) / sizeof(zones[0]) == 5, "Expected five zones");

inline bool uniqueRom(uint64_t id) {
  unsigned n = 0;
  for (const auto &z : zones) if (z.rom == id) ++n;
  return id && n == 1;
}
