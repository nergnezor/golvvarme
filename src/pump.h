#pragma once
#include "control.h"
struct Outputs {
  bool valve[N] = {};
  uint32_t opened[N] = {};
  bool pump = false;
  void tick(uint32_t now, uint32_t last, bool armed, bool managed, uint32_t delayMs,
            const bool *enabled, const Zone *rooms) {
    pump = false;
    for (unsigned i = 0; i < N; i++) {
      bool on =
          armed && (now - last < MAX_AGE) && enabled[i] && rooms[i].valid >= 2 && rooms[i].demand;
      if (on && !valve[i])
        opened[i] = now;
      valve[i] = on;
      if (managed && on && uint32_t(now - opened[i]) >= delayMs)
        pump = true;
    }
  }
};
