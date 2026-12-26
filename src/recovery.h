#pragma once
#include <stdint.h>

namespace floorctrl {
struct Recovery {
  static constexpr uint32_t holdMs = 5000;
  static constexpr uint32_t windowMs = 15 * 60 * 1000;
  bool active = false;
  uint32_t opened = 0;
  bool released = false, tracking = false;
  uint32_t pressed = 0;

  // Require a release after boot and between activations.
  bool button(uint32_t now, bool down) {
    if (!down) {
      released = true;
      tracking = false;
    } else if (released) {
      if (!tracking) {
        tracking = true;
        pressed = now;
      } else if (now - pressed >= holdMs) {
        released = tracking = false;
        return true;
      }
    }
    return false;
  }
  bool expired(uint32_t now) const { return active && now - opened >= windowMs; }
};
} // namespace floorctrl
