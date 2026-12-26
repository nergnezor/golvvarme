#pragma once
#include "demo.h"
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
                  bool inverse = false) {
  const int width = font[2], height = font[3];
  const int shift = height == 6 ? 2 : 0;
  for (; *text && x < 64; ++text, x += (width + 1) * scale) {
    if (*text < font[4] || *text >= font[4] + font[5])
      continue;
    const auto *glyph = font + 6 + (*text - font[4]) * width;
    for (int col = 0; col < width * scale; ++col)
      for (int row = 0; row < height * scale; ++row)
        if (glyph[col / scale] & (1u << (shift + row / scale)))
          dot(frame, x + col, y + row, !inverse);
  }
}

inline void temperature(char (&text)[8], float t) {
  if (std::isfinite(t))
    snprintf(text, sizeof text, "%.1f", t);
  else
    snprintf(text, sizeof text, "--");
}

constexpr unsigned spans[] = {7, 1, 3};
constexpr unsigned spanCount = sizeof spans / sizeof spans[0];

struct GraphButton {
  unsigned selected = 0;
  bool raw = false, down = false;
  uint32_t changed = 0, pressed = 0;

  unsigned next() const { return (selected + 1) % spanCount; }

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
    for (int y = 9; y < 128; y += 7)
      dot(frame, 6 + (32 * tick + divisions / 2) / divisions, y);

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

  const float scale = 16 / range;
  for (unsigned i = 0; i < N; ++i) {
    const int baseline = 20 + 24 * i;
    int previous = -1;
    for (int sample = 0; sample < 64; ++sample) {
      const int x = 6 + (sample * 32 + 31) / 63;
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

inline void flame(Frame &frame, int top) {
  constexpr uint8_t rows[] = {8, 12, 14, 46, 127, 119, 99, 54};
  for (int y = 0; y < 8; ++y)
    for (int x = 0; x < 7; ++x)
      if (rows[y] & (64 >> x))
        dot(frame, 40 + x, top + y);
}

inline void renderGraphs(Frame &frame, const Controller &state, const History &history,
                         const GraphButton &button, const uint8_t *large, const uint8_t *small) {
  label(frame, 0, 0, history.demo ? "DEMO" : state.armed ? "DRIFT" : "STOPP", small);
  const unsigned days = spans[button.selected];
  const char current[] = {char('0' + days), 'D', 0};
  const char next[] = {char('0' + spans[button.next()]), 'D', 0};
  label(frame, 22, 0, current, small);
  for (int x = 33; x < 64; ++x)
    for (int y = 0; y < 7; ++y)
      dot(frame, x, y, !button.down);
  label(frame, 35, 1, "BOOT", small, 1, !button.down);
  for (int y = -2; y <= 2; ++y)
    dot(frame, 53 - abs(y), 3 + y, button.down);
  label(frame, 56, 1, next, small, 1, !button.down);
  drawChart(frame, history.weeks, days);
  for (unsigned i = 0; i < N; ++i) {
    const int center = 20 + 24 * i;
    const char zone[] = {char('1' + i), 0};
    for (int x = 0; x < 5; ++x)
      for (int y = -4; y <= 4; ++y)
        dot(frame, x, center + y);
    label(frame, 1, center - 2, zone, small, 1, true);
    char text[8];
    temperature(text, history.weeks[i].values[63]);
    const int width = strlen(text) > 4 ? 4 : 6;
    label(frame, 65 - width * int(strlen(text)), center - 7, text, width == 4 ? small : large);
    temperature(text, state.cfg.target[i]);
    label(frame, 65 - 4 * int(strlen(text)), center + 3, text, small);
    if (heating(state, history, i))
      flame(frame, center + 2);
  }
}
} // namespace floorctrl
