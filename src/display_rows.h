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

inline bool showTarget(float actual, float target) {
  return std::isfinite(actual) && targetOK(target) &&
         lroundf(actual * 10) != lroundf(target * 10);
}

// Keep the original double-size digits (6 x 10). Pack the decimal point
// tightly so even 28.0 fits inside a 25-pixel wide label.
inline void reading(Frame &frame, int x, int y, float c, const uint8_t *font, bool inverse) {
  const int tenths = int(lroundf(c * 10));
  char whole[14];
  snprintf(whole, sizeof whole, "%s%d", tenths < 0 ? "-" : "", abs(tenths) / 10);
  const bool decimal = tenths % 10 && strlen(whole) <= 2;
  const int width = int(strlen(whole)) * 8 - 2 + (decimal ? 10 : 0);
  const int left = x - width / 2;
  for (int dy = -6; dy <= 6; ++dy)
    for (int dx = -12; dx <= 12; ++dx)
      dot(frame, x + dx, y + dy, inverse);
  label(frame, left, y - 5, whole, font, 2, inverse);
  if (decimal) {
    const int frac = left + width - 6;
    for (int row = 3; row <= 4; ++row)
      for (int col = 2; col <= 3; ++col)
        dot(frame, frac - col, y + row, !inverse);
    const char digit[] = {char('0' + abs(tenths) % 10), 0};
    label(frame, frac, y - 5, digit, font, 2, inverse);
  }
}

// Move a pair only as far as necessary to stay clear of walls.
inline bool pairPosition(const Layout &layout, unsigned zone, Spot &pos) {
  for (const auto &room : rooms) {
    if (!room.contains(layout.zones[zone]) || room.right - room.left < 26 ||
        room.bottom - room.top < 28)
      continue;
    pos.x = std::max(room.left + 13, std::min(room.right - 13, layout.zones[zone].x));
    pos.y = std::max(room.top + 14, std::min(room.bottom - 14, layout.zones[zone].y));
    for (unsigned j = 0; j < N; ++j)
      if (j != zone && room.contains(layout.zones[j]))
        return false;
    return true;
  }
  return false;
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

inline void drawRooms(Frame &frame, const Layout &layout, const bool (&active)[N], uint32_t now) {
  for (const auto &wall : walls)
    for (int x = wall.x1; x <= wall.x2; ++x)
      for (int y = wall.y1; y <= wall.y2; ++y)
        dot(frame, x, y);

  unsigned index = 0;
  for (const Room &room : rooms) {
    const unsigned phase = (now % 4800 + index++ * 739) % 4800;
    bool warm = false;
    for (unsigned i = 0; i < N; ++i)
      warm |= active[i] && room.contains(layout.zones[i]);
    if (!warm)
      continue;

    // Three rising wave fronts. Taper each one near the floor and ceiling.
    const int height = room.bottom - room.top - 6;
    if (height < 3)
      continue;
    const int mid = (room.left + room.right) / 2;
    for (unsigned wave = 0; wave < 3; ++wave) {
      const float t = ((phase + wave * 1600) % 4800) / 4800.0f;
      const float fade = std::min(1.0f, 6.0f * std::min(t, 1.0f - t));
      const int radius = int((room.right - room.left - 6) * 0.5f * fade);
      if (radius < 2)
        continue;
      for (int dx = -radius; dx <= radius; ++dx) {
        const float ripple = 1.65f * sinf(dx * 0.31f + 6.2831853f * t + wave * 2.0943951f);
        Spot q{mid + dx, int(lroundf(room.bottom - 3 - height * t + ripple))};
        if (room.contains(q) && q.y >= room.top + 2 && q.y <= room.bottom - 2)
          dot(frame, q.x, q.y);
      }
    }
  }
}

inline void renderPlan(Frame &frame, const Controller &state, const History &history,
                       const Layout &layout, const uint8_t *small,
                       uint32_t now) {
  bool active[N];
  for (unsigned i = 0; i < N; ++i)
    active[i] = heating(state, history, i);
  drawRooms(frame, layout, active, now);

  for (unsigned i = 0; i < N; ++i) {
    const auto &p = layout.zones[i];
    const float actual = history.weeks[i].values[63];
    const float target = state.cfg.target[i];
    if (showTarget(actual, target)) {
      Spot center{};
      if (pairPosition(layout, i, center)) {
        reading(frame, center.x, center.y - 7, actual, small, false);
        reading(frame, center.x, center.y + 7, target, small, true);
        continue;
      }
    }
    char text[8];
    for (int y = -6; y <= 6; ++y)
      for (int x = -8; x <= 8; ++x)
        dot(frame, p.x + x, p.y + y, false);
    const bool alternate = showTarget(actual, target) && (now % 5000 >= 3000);
    temperature(text, alternate ? target : actual);
    if (alternate)
      for (int y = -6; y <= 6; ++y)
        for (int x = -8; x <= 8; ++x)
          dot(frame, p.x + x, p.y + y);
    const int count = strlen(text);
    const int textY = p.y;
    if (count > 2)
      label(frame, p.x - 5, textY - 2, text, small);
    else
      label(frame, p.x - (4 * count - 1), textY - 5, text, small, 2, alternate);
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
    if (heating(state, history, i)) {
      heatingBorder(frame, center - 12);
      drawFire(frame, center - 12, now);
    }
    const float actual = history.weeks[i].values[63];
    const float target = state.cfg.target[i];
    if (showTarget(actual, target)) {
      reading(frame, 18, center + 3, actual, small, false);
      reading(frame, 45, center + 3, target, small, true);
    } else {
      char text[8];
      temperature(text, actual);
      constexpr int scale = 2;
      const int width = (6 * int(strlen(text)) - 1) * scale;
      label(frame, (64 - width) / 2, center - 2, text, large, scale, false, 11);
    }
  }
  drawChart(frame, history.weeks, days);
}
} // namespace floorctrl
