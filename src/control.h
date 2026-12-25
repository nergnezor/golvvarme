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

constexpr unsigned N = 5;
constexpr uint32_t MAX_AGE = 25000;
inline bool targetOK(float t) { return t >= 7 && t <= 28; }
inline bool offsetOK(float v) { return v >= -3 && v <= 3; }
struct Outputs {
  bool valve[N] = {};
  uint32_t opened[N] = {};
  bool pump = false;
  void tick(uint32_t now, uint32_t last, bool armed, bool managed,
            uint32_t delayMs, const bool *enabled, const Zone *rooms) {
    pump = false;
    for (unsigned i=0; i<N; i++) {
      bool on = armed && (now-last < MAX_AGE) && enabled[i] &&
                rooms[i].valid >= 2 && rooms[i].demand;
      if (on && !valve[i]) opened[i] = now;
      valve[i] = on;
      if (managed && on && uint32_t(now-opened[i]) >= delayMs) pump = true;
    }
  }
};
