#include "../src/display_rows.h"
#include <cassert>

using namespace floorctrl;

bool lit(const Frame &frame, int x, int y) {
  return frame[128 * (7 - x / 8) + y] & (0x80u >> (x % 8));
}

int main() {
  Frame corners{};
  dot(corners, 0, 0);
  assert(corners[896] == 128);
  dot(corners, 63, 0);
  assert(corners[0] == 1);
  dot(corners, 0, 127);
  assert(corners[1023] == 128);
  dot(corners, 63, 127);
  assert(corners[127] == 1);

  Controller state{};
  assert(initialLayout.valid());
  auto positions = initialLayout;
  positions.zones[1] = positions.zones[0];
  assert(!positions.valid());
  positions = initialLayout;
  positions.zones[0].y = 15;
  assert(!positions.valid());
  positions.zones[0] = {55, 121};
  assert(!positions.valid());
  for (const auto &wall : walls) {
    assert(wall.x1 <= wall.x2 && wall.x2 < 64 && wall.y1 >= 8 && wall.y2 < 128);
    assert(wall.y1 <= wall.y2 && (wall.x1 == wall.x2 || wall.y1 == wall.y2));
  }
  bool active[N]{};
  Frame still{};
  drawRooms(still, initialLayout, active, 0);
  for (int y = 87; y < 126; ++y)
    for (int x = 32; x < 62; ++x)
      assert(lit(still, x, y) == (x >= 36 && x <= 57 && y >= 92 && y <= 120 && y % 4 == 0));
  for (int y = 49; y < 86; ++y)
    assert(!lit(still, 31, y));
  assert(rooms[3].contains(initialLayout.zones[3]));
  for (const auto &wall : walls)
    for (int x = wall.x1; x <= wall.x2; ++x)
      for (int y = wall.y1; y <= wall.y2; ++y)
        assert(lit(still, x, y));
  for (unsigned i = 0; i < N; ++i) {
    active[i] = true;
    Frame first{};
    drawRooms(first, initialLayout, active, 0);
    bool moved = false;
    for (uint32_t t = 0; t <= 4800; t += 16) {
      Frame current{};
      drawRooms(current, initialLayout, active, t);
      moved |= memcmp(first, current, sizeof first) != 0;
      if (t == 4800)
        assert(memcmp(first, current, sizeof first) == 0);
      for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 64; ++x)
          if (lit(current, x, y) != lit(still, x, y))
            assert(!lit(still, x, y) && rooms[i].contains({x, y}));
    }
    assert(moved);
    active[i] = false;
  }
  assert(!showDemo(state, false));
  assert(showDemo(state, true));
  state.armed = true;
  assert(!showDemo(state, true));
  state.armed = false;
  Controller heat{};
  History simulated;
  heat.cfg.target[0] = 21;
  simulated.demo = true;
  simulated.weeks[0].values[63] = 20.5f;
  assert(heating(heat, simulated, 0) && !heat.out.valve[0]);
  simulated.weeks[0].values[63] = 20.6f;
  assert(!heating(heat, simulated, 0));
  simulated.demo = false;
  heat.zones[0].demand = true;
  assert(!heating(heat, simulated, 0));
  heat.out.valve[0] = true;
  assert(heating(heat, simulated, 0));
  heat.cfg.managed = true;
  assert(!heating(heat, simulated, 0));
  heat.out.pump = true;
  assert(heating(heat, simulated, 0) && !heating(heat, simulated, 1));
  const uint8_t blankFont[] = {0, 0, 3, 6, 0, 0};
  heat.cfg.target[0] = 20.6f;
  Frame plan{};
  renderPlan(plan, heat, simulated, initialLayout, blankFont, 1000);
  for (unsigned i = 0; i < N; ++i) {
    auto p = numberSpot(initialLayout, i);
    for (int y = -6; y <= 6; ++y)
      for (int x = -8; x <= 8; ++x)
        assert(!lit(plan, p.x + x, p.y + y));
  }
  const uint8_t testFont[] = {0, 0, 3, 6, '2', 1, 0x7c, 0x04, 0x7c};
  heat.cfg.target[0] = 22;
  simulated.weeks[0].values[63] = 22;
  simulated.weeks[1].values[63] = 22;
  for (uint32_t ms = 0; ms < 4000; ms += 33) {
    Frame sample{};
    renderPlan(sample, heat, simulated, initialLayout, testFont, ms);
    for (unsigned i = 0; i < 2; ++i) {
      auto p = numberSpot(initialLayout, i);
      int first = -6;
      while (first <= 6 && !lit(sample, p.x - 7, p.y + first))
        ++first;
      assert(first == -5);
    }
  }
  Week trace{};
  for (float &v : trace.values) v = NAN;
  trace.values[0] = 22;
  trace.values[63] = 20;
  Frame chart{};
  roomTrace(chart, rooms[0], trace, 21);
  assert(lit(chart, 3, 25) && lit(chart, 29, 33));
  assert(lit(chart, 15, 29) && !lit(chart, 16, 29));
  for (int y = 0; y < 128; ++y)
    if (y != 29) assert(!lit(chart, 15, y));
  Frame scale{};
  assert(plotY(scale, 5, 20, 7, 1) == 16);
  assert(plotY(scale, 5, 20, 10, 1) == 16);
  assert(plotY(scale, 5, 20, 7, -4) == 27 && lit(scale, 5, 26));
  History history;
  for (unsigned h = 0; h <= weekHours; ++h) {
    history.update(state, true, h * 3600000u, h);
    for (unsigned i = 0; i < N; ++i) {
      auto &week = history.weeks[i];
      assert(week.values[63] == demoTemperature(i, h));
      assert(week.values[0] == demoTemperature(i, float(h) - weekHours));
      assert(!state.out.valve[i] && !state.out.pump && std::isnan(state.temperature(i)));
    }
  }

  state.batch.add(42, -10);
  assert(!showDemo(state, true));
  history.update(state, false, 0, 0);
  for (auto &week : history.weeks)
    for (auto value : week.values)
      assert(std::isnan(value));
  state.batch.found = 0;
  state.cfg.rom[4] = 42;
  assert(!showDemo(state, true));
  state.batch.add(42, -10);
  state.zones[4].valid = 2;
  const uint32_t start = UINT32_MAX - 100;
  const uint32_t interval = 9600000;
  History real;
  real.update(state, false, start, 0);
  state.batch.measured[0] = 50;
  real.update(state, false, start + interval, 0);
  auto &week = real.weeks[4];
  assert(week.values[62] == -10 && week.values[63] == 50);
  state.haveSample = true;
  state.tick(MAX_AGE);
  real.update(state, false, start + interval + MAX_AGE, 0);
  assert(std::isnan(week.values[63]));
  char row[8];
  temperature(row, week.values[63]);
  assert(!strcmp(row, "--"));
  temperature(row, week.values[62]);
  assert(!strcmp(row, "-10"));
  temperature(row, 20.5f);
  assert(!strcmp(row, "21"));
  temperature(row, -0.3f);
  assert(!strcmp(row, "0"));
  state.cfg.rom[4] = 43;
  real.update(state, false, start + interval * 2, 0);
  for (auto value : week.values)
    assert(std::isnan(value));
}
