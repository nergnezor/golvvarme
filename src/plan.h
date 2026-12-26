#pragma once
#include "control.h"

namespace floorctrl {
struct Spot {
  int x, y;
};
struct Layout {
  Spot zones[N];

  bool valid() const {
    for (unsigned i = 0; i < N; ++i) {
      const auto &p = zones[i];
      if (p.x < 9 || p.x > 54 || p.y < 16 || p.y > 120)
        return false;
      for (unsigned j = 0; j < i; ++j)
        if (abs(p.x - zones[j].x) < 18 && abs(p.y - zones[j].y) < 15)
          return false;
    }
    return true;
  }
};

struct Wall {
  uint8_t x1, y1, x2, y2;
};
struct Room {
  int left, top, right, bottom;

  bool contains(Spot p) const {
    return left < p.x && p.x < right && top < p.y && p.y < bottom;
  }
};
#if __has_include("plan.local.h")
#include "plan.local.h"
#else
#include "plan.example.h"
#endif
} // namespace floorctrl
