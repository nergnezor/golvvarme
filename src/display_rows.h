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

struct Week {
  float values[64];
  uint64_t rom = 0;
  float offset = 0;
};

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
    const int height = 5;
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
        if (room.contains(q) && q.y >= room.bottom - 9 && q.y <= room.bottom - 2)
          dot(frame, q.x, q.y);
      }
    }
  }
}

// Both views use four pixels per degree. Thicken clipped samples inward.
inline int plotY(Frame &frame, int x, int mid, int radius, float delta) {
  const float offset = delta * 4.f;
  if (fabsf(offset) <= radius) return mid - int(lroundf(offset));
  const int sign = offset > 0 ? 1 : -1;
  dot(frame, x, mid - sign * (radius - 1));
  return mid - sign * radius;
}

// The dotted reference is always the current setpoint. Gaps break the trace.
inline void roomTrace(Frame &frame, const Room &room, const Week &week, float target) {
  const int left = room.left + 2, right = room.right - 2;
  const int mid = (room.top + room.bottom + 1) / 2;
  const int radius = std::min(mid - room.top - 14, room.bottom - mid - 10);
  if (radius < 1 || right <= left || !targetOK(target)) return;
  for (int x = left; x <= right; x += 3) dot(frame, x, mid);
  if (radius >= 4) {
    dot(frame, left, mid - 4);
    dot(frame, left, mid + 4);
  }
  int previous = -1;
  for (int j = 0; j < 64; ++j) {
    const float v = week.values[j];
    if (!std::isfinite(v)) {
      previous = -1;
      continue;
    }
    const int x = left + (j * (right - left) + 31) / 63;
    const int y = plotY(frame, x, mid, radius, v - target);
    if (previous >= 0)
      while (previous != y) {
        dot(frame, x, previous);
        previous += previous < y ? 1 : -1;
      }
    dot(frame, x, y);
    previous = y;
  }
}

inline Spot numberSpot(const Layout &layout, unsigned zone) {
  const auto p = layout.zones[zone];
  for (const auto &room : rooms) {
    if (!room.contains(p) || room.right - room.left < 19 || room.bottom - room.top < 32)
      continue;
    for (unsigned j = 0; j < N; ++j)
      if (j != zone && room.contains(layout.zones[j])) return p;
    return {std::max(room.left + 9, std::min(room.right - 9, p.x)),room.top + 7};
  }
  return p;
}

inline void renderWeek(Frame &frame,const Controller &state,const History &history,const uint8_t *font) {
  for (int i=0;i<5;i++) {
    const auto &row=history.weeks[i].values;
    const int mid=20+i*24;
    char zone[]={char('1'+i),0};
    label(frame,0,mid-2,zone,font);
    float low=INFINITY, high=-INFINITY;
    for(float v:row) if(std::isfinite(v)){low=fminf(low,v);high=fmaxf(high,v);}
    if(low>high){label(frame,30,mid-2,"--",font);continue;}
    const float center=state.cfg.target[i];
    if(!targetOK(center))continue;

    for(int x=5;x<64;x+=3)dot(frame,x,mid);
    for(int offset=-8;offset<=8;offset+=4) {
      dot(frame,4,mid+offset);
      if(offset!=0)dot(frame,3,mid+offset);
    }
    int prev=-1;
    for(int j=0;j<64;j++){
      if(!std::isfinite(row[j])){prev=-1;continue;}
      int x=5+(j*58+31)/63, y=plotY(frame, x, mid, 10, row[j]-center);
      if(prev>=0)while(prev!=y){dot(frame,x,prev);prev+=prev<y?1:-1;}
      dot(frame,x,y);prev=y;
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
    const auto p = numberSpot(layout, i);
    for (const auto &room : rooms)
      if (room.contains(p)) roomTrace(frame, room, history.weeks[i], state.cfg.target[i]);
    const float actual = history.weeks[i].values[63];
    char text[8];
    for (int y = -6; y <= 6; ++y)
      for (int x = -8; x <= 8; ++x)
        dot(frame, p.x + x, p.y + y, false);
    temperature(text, actual);
    const int count = strlen(text);
    const int textY = p.y;
    if (count > 2)
      label(frame, p.x - 5, textY - 2, text, small);
    else
      label(frame, p.x - (4 * count - 1), textY - 5, text, small, 2);
  }
}

} // namespace floorctrl
