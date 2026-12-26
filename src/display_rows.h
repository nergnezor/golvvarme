#pragma once
#include "demo.h"
#include "plan.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>

namespace floorctrl {
using Frame = uint8_t[1024];

// Rotate logical portrait coordinates counterclockwise into the SSD1306 page buffer.
inline void dot(Frame &frame, int x, int y, bool on = true) {
  if (x < 0 || x >= 64 || y < 0 || y >= 128)
    return;
  auto &column = frame[128 * (7 - x / 8) + y];
  const uint8_t mask = 0x80u >> (x % 8);
  if (on)
    column |= mask;
  else
    column &= ~mask;
}

inline void label(Frame &frame, int x, int y, const char *text, const uint8_t *font, int scale = 1,
                  bool inverse = false, int outputHeight = 0) {
  const int width = font[2], height = font[3];
  const int shift = height == 6 ? 2 : 0;
  if (!outputHeight)
    outputHeight = height * scale;
  for (; *text && x < 64; ++text, x += (width + 1) * scale) {
    if (*text < font[4] || *text >= font[4] + font[5])
      continue;
    const auto *glyph = font + 6 + (*text - font[4]) * width;
    for (int row = 0; row < outputHeight; ++row) {
      const int sourceRow = (2 * row + 1) * height / (2 * outputHeight);
      for (int col = 0; col < width * scale; ++col)
        if (glyph[col / scale] & (1u << (shift + sourceRow)))
          dot(frame, x + col, y + row, !inverse);
    }
  }
}

inline void temperature(char (&text)[8], float t) {
  if (std::isfinite(t))
    snprintf(text, sizeof text, "%ld", lroundf(t));
  else
    snprintf(text, sizeof text, "--");
}

constexpr unsigned spans[] = {7, 1, 3};
constexpr unsigned spanCount = sizeof spans / sizeof spans[0];

struct GraphButton {
  unsigned selected = spanCount;
  bool raw = false, down = false;
  uint32_t changed = 0, pressed = 0;

  unsigned next() const { return (selected + 1) % (spanCount + 1); }

  void poll(uint32_t now, bool button) {
    if (raw != button) {
      raw = button;
      changed = now;
    }
    if (raw == down || now - changed < 30)
      return;
    down = raw;
    if (down)
      pressed = changed;
    else if (changed - pressed < 1000)
      selected = next();
  }
};

struct Week {
  float values[64];
  uint64_t rom = 0;
  float offset = 0;
};

inline void drawChart(Frame &frame, const Week (&weeks)[N], unsigned days) {
  const int divisions = days == 1 ? 4 : days;
  for (int tick = 1; tick < divisions; ++tick)
    for (unsigned i = 0; i < N; ++i)
      for (int y = 11; y <= 15; y += 4)
        dot(frame, 2 + (59 * tick + divisions / 2) / divisions, y + 24 * i);

  float centers[N]{};
  float range = 2;
  for (unsigned i = 0; i < N; ++i) {
    float low = INFINITY, high = -INFINITY;
    for (float value : weeks[i].values) {
      if (std::isfinite(value)) {
        low = fminf(low, value);
        high = fmaxf(high, value);
      }
    }
    if (low <= high) {
      centers[i] = (low + high) / 2;
      range = fmaxf(range, high - low);
    }
  }

  const float scale = 6 / range;
  for (unsigned i = 0; i < N; ++i) {
    const int baseline = 13 + 24 * i;
    int previous = -1;
    for (int sample = 0; sample < 64; ++sample) {
      const int x = 2 + (sample * 59 + 31) / 63;
      const float value = weeks[i].values[sample];
      if (!std::isfinite(value)) {
        previous = -1;
        continue;
      }
      const int y = lroundf(baseline - (value - centers[i]) * scale);
      if (previous >= 0)
        while (previous != y) {
          dot(frame, x, previous);
          previous += previous < y ? 1 : -1;
        }
      dot(frame, x, y);
      previous = y;
    }
  }
}

struct History {
  Week weeks[N]{};
  bool started = false, demo = false;
  uint32_t last = 0;

  void update(const Controller &state, bool simulated, uint32_t now, float hour, unsigned days = 7) {
    const unsigned hours = days * 24;
    const bool reset = !started || demo != simulated;
    started = true;
    demo = simulated;
    if (reset)
      last = now;
    if (demo) {
      if (!reset && now - last < 60000)
        return;
      last = now;
      for (unsigned i = 0; i < N; ++i)
        for (int x = 0; x < 64; ++x)
          weeks[i].values[x] = demoTemperature(i, hour - (63 - x) * hours / 63.0f);
      return;
    }
    const uint32_t interval = hours * 3600000u / 63;
    const unsigned steps = (now - last) / interval;
    last += steps * interval;
    for (unsigned i = 0; i < N; ++i) {
      auto &week = weeks[i];
      if (reset || week.rom != state.cfg.rom[i] || week.offset != state.cfg.offset[i]) {
        week.rom = state.cfg.rom[i];
        week.offset = state.cfg.offset[i];
        for (auto &value : week.values)
          value = NAN;
      } else if (steps) {
        for (unsigned x = 0; x < 63; ++x)
          week.values[x] = x + steps < 64 ? week.values[x + steps] : NAN;
      }
      week.values[63] = state.temperature(i);
    }
  }
};

inline bool heating(const Controller &state, const History &history, unsigned zone) {
  if (history.demo)
    return history.weeks[zone].values[63] <= state.cfg.target[zone] - 0.5f;
  return state.out.valve[zone] && (!state.cfg.managed || state.out.pump);
}

inline void heatingBorder(Frame &frame, int top) {
  for (int x = 2; x <= 61; ++x) {
    dot(frame, x, top);
    dot(frame, x, top + 22);
  }
  for (int y = 1; y < 22; ++y) {
    const int inset = y == 1 || y == 21 ? 1 : 0;
    dot(frame, inset, top + y);
    dot(frame, 63 - inset, top + y);
  }
}

inline void drawFire(Frame &frame, int top, uint32_t now) {
  const float time = (now % 12000) * (6.2831853f / 12000);
  for (int side = 0; side < 2; ++side) {
    for (int tongue = 0; tongue < 3; ++tongue) {
      const float phase = top + side * 4.1f + tongue * 2.3f;
      const int base = 4 + 3 * tongue;
      const int height = 6 + lroundf(2 * sinf(17 * time + phase) + sinf(31 * time - phase));
      for (int h = 1; h <= height; ++h) {
        const int sway = lroundf(2.0f * h / height * sinf(13 * time + phase - h * 0.6f));
        const int radius = h * 2 <= height ? 1 : 0;
        for (int dx = -radius; dx <= radius; ++dx) {
          const int x = base + sway + dx;
          dot(frame, side ? 63 - x : x, top + 22 - h);
        }
      }
      const int rise = (now / 100 + top + 5 * tongue + 7 * side) % 16;
      if (rise < 9) {
        const int x = base + lroundf(2 * sinf(9 * time + phase));
        dot(frame, side ? 63 - x : x, top + 17 - rise);
      }
    }
  }
}

inline float wallMotion(uint32_t now, unsigned room) {
  const float t = (now % 12000) * (6.2831853f / 12000);
  const float amplitude = 1.2f + 0.8f * sinf(3 * t + room * 2.1f);
  return amplitude * sinf(38 * t + room * 1.7f);
}

inline void drawWalls(Frame &frame, const Layout &layout, const bool (&active)[N], uint32_t now) {
  constexpr unsigned count = sizeof rooms / sizeof rooms[0];
  float motion[count]{};
  for (unsigned r = 0; r < count; ++r)
    for (unsigned i = 0; i < N; ++i)
      if (active[i] && rooms[r].contains(layout.zones[i])) {
        motion[r] = wallMotion(now, r);
        break;
      }

  for (const auto &wall : walls) {
    const bool vertical = wall.x1 == wall.x2;
    const int fixed = vertical ? wall.x1 : wall.y1;
    const int start = vertical ? wall.y1 : wall.x1;
    const int end = vertical ? wall.y2 : wall.x2;
    for (int pos = start; pos <= end; ++pos) {
      int shift = 0;
      for (unsigned r = 0; r < count; ++r) {
        if (!motion[r])
          continue;
        const auto &room = rooms[r];
        const int nearEdge = vertical ? room.left : room.top;
        const int farEdge = vertical ? room.right : room.bottom;
        if (fixed != nearEdge && fixed != farEdge)
          continue;
        const int lo = vertical ? room.top : room.left;
        const int hi = vertical ? room.bottom : room.right;
        if (pos <= lo || pos >= hi)
          continue;
        // Anchor corners and door jambs while the center of the wall flexes.
        const float u = float(pos - lo) / (hi - lo);
        shift = lroundf(motion[r] * 4 * u * (1 - u)) * (fixed == nearEdge ? -1 : 1);
        break;
      }
      const int minCoord = vertical ? 0 : 8;
      const int maxCoord = vertical ? 63 : 127;
      int limit = std::min({pos - start, end - pos, fixed - minCoord, maxCoord - fixed});
      if (shift) {
        for (const auto &p : layout.zones) {
          const int distance = (vertical ? p.x : p.y) - fixed;
          if (distance * shift <= 0)
            continue;
          const int gap = abs(distance) - (vertical ? 10 : 8);
          const int along = abs(pos - (vertical ? p.y : p.x)) - (vertical ? 6 : 8);
          limit = std::min(limit, std::max({0, gap, along}));
        }
        for (const auto &other : walls) {
          if (vertical && other.y1 == other.y2 && other.x1 <= fixed && fixed <= other.x2)
            limit = std::min(limit, abs(pos - other.y1));
          if (!vertical && other.x1 == other.x2 && other.y1 <= fixed && fixed <= other.y2)
            limit = std::min(limit, abs(pos - other.x1));
        }
      }
      const int coord = fixed + std::max(-limit, std::min(limit, shift));
      dot(frame, vertical ? coord : pos, vertical ? pos : coord);
    }
  }
}

inline void renderPlan(Frame &frame, const Controller &state, const History &history,
                       const Layout &layout, const uint8_t *small,
                       uint32_t now) {
  bool active[N];
  for (unsigned i = 0; i < N; ++i)
    active[i] = heating(state, history, i);
  drawWalls(frame, layout, active, now);

  for (unsigned i = 0; i < N; ++i) {
    const auto &p = layout.zones[i];
    for (int y = -6; y <= 6; ++y)
      for (int x = -8; x <= 8; ++x)
        dot(frame, p.x + x, p.y + y, false);
    char text[8];
    temperature(text, history.weeks[i].values[63]);
    const int count = strlen(text);
    const float phase = (now % 4000) * (6.2831853f / 4000) + i * 1.2f;
    const int textY = p.y + (active[i] ? lroundf(sinf(phase)) : 0);
    if (count > 2)
      label(frame, p.x - 5, textY - 2, text, small);
    else
      label(frame, p.x - (4 * count - 1), textY - 5, text, small, 2);
  }
}

inline void renderGraphs(Frame &frame, const Controller &state, const History &history,
                         const GraphButton &button, const uint8_t *large, const uint8_t *small,
                         uint32_t now, const Layout &layout) {
  label(frame, 0, 0, history.demo ? "DEMO" : state.armed ? "DRIFT" : "STOPP", small);
  const bool plan = button.selected == spanCount;
  const unsigned days = plan ? 0 : spans[button.selected];
  const char current[] = {char('0' + days), 'D', 0};
  const bool nextPlan = button.next() == spanCount;
  const char next[] = {char('0' + (nextPlan ? 0 : spans[button.next()])), 'D', 0};
  if (!plan)
    label(frame, 22, 0, current, small);
  for (int x = 33; x < 64; ++x)
    for (int y = 0; y < 7; ++y)
      dot(frame, x, y, !button.down);
  label(frame, 35, 1, "BOOT", small, 1, !button.down);
  for (int y = -2; y <= 2; ++y)
    dot(frame, 53 - abs(y), 3 + y, button.down);
  if (nextPlan) {
    for (int dy = 0; dy <= 2; ++dy)
      for (int x = -dy; x <= dy; ++x)
        dot(frame, 59 + x, 1 + dy, button.down);
    for (int x = 57; x <= 61; ++x)
      for (int y = 4; y <= 5; ++y)
        dot(frame, x, y, x == 59 ? !button.down : button.down);
  } else {
    label(frame, 56, 1, next, small, 1, !button.down);
  }
  if (plan)
    return renderPlan(frame, state, history, layout, small, now);
  for (unsigned i = 0; i < N; ++i) {
    const int center = 20 + 24 * i;
    char text[8];
    temperature(text, history.weeks[i].values[63]);
    constexpr int scale = 2;
    const int width = (6 * int(strlen(text)) - 1) * scale;
    label(frame, (64 - width) / 2, center - 2, text, large, scale, false, 11);
    if (heating(state, history, i)) {
      heatingBorder(frame, center - 12);
      drawFire(frame, center - 12, now);
    }
  }
  drawChart(frame, history.weeks, days);
}
} // namespace floorctrl
