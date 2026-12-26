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
  GraphButton button;
  button.poll(0, true);
  button.poll(15, false);
  button.poll(50, false);
  assert(!button.down && spans[button.selected] == 7);
  uint32_t press = UINT32_MAX - 50;
  for (auto days : spans) {
    assert(spans[button.selected] == days);
    const auto expected = button.next();
    button.poll(press, true);
    button.poll(press + 33, true);
    assert(button.down && spans[button.selected] == days);
    button.poll(press + 100, false);
    button.poll(press + 133, false);
    assert(!button.down && button.selected == expected);
    press += 200;

    History window;
    window.update(state, true, 0, 168, days);
    assert(window.weeks[0].values[0] == demoTemperature(0, 168 - days * 24));
    assert(window.weeks[0].values[63] == demoTemperature(0, 168));
  }
  assert(spans[button.selected] == 7);
  button.poll(press, true);
  button.poll(press + 33, true);
  button.poll(press + 1000, false);
  button.poll(press + 1033, false);
  assert(!button.down && spans[button.selected] == 7);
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
  Frame icon{};
  flame(icon, 118);
  assert(lit(icon, 43, 118) && lit(icon, 40, 122) && lit(icon, 46, 122));
  for (int y = 0; y < 128; ++y)
    for (int x = 0; x < 64; ++x)
      if (lit(icon, x, y))
        assert(x >= 40 && x <= 46 && y >= 118 && y <= 125);
  History history;
  for (unsigned h = 0; h <= weekHours; ++h) {
    history.update(state, true, h * 3600000u, h);
    Frame frame{};
    drawChart(frame, history.weeks, 7);
    for (int x = 0; x < 64; ++x)
      for (int y = 0; y < 128; ++y)
        if (y < 9 || x < 6 || x > 38)
          assert(!lit(frame, x, y));
    for (unsigned i = 0; i < N; ++i) {
      auto &week = history.weeks[i];
      assert(week.values[63] == demoTemperature(i, h));
      assert(week.values[0] == demoTemperature(i, float(h) - weekHours));
      const int top = 12 + 24 * i;
      for (int x = 6; x <= 38; ++x) {
        bool visible = false;
        for (int y = top; y <= top + 16; ++y)
          visible |= lit(frame, x, y);
        assert(visible);
      }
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
  Frame frame{};
  drawChart(frame, real.weeks, 7);
  assert(lit(frame, 37, 124) && lit(frame, 38, 108));
  for (int y = 0; y < 108; ++y)
    assert(!lit(frame, 38, y));

  Week curves[N]{};
  for (unsigned i = 0; i < N; ++i) {
    for (auto &value : curves[i].values)
      value = NAN;
    curves[i].values[0] = 18 + i;
    curves[i].values[4] = 19 + i;
  }
  curves[0].values[6] = 22;
  Frame chart{};
  drawChart(chart, curves, 1);
  for (unsigned i = 0; i < N; ++i) {
    const int bottom = (i == 0 ? 28 : 22) + 24 * i;
    assert(lit(chart, 6, bottom) && lit(chart, 8, bottom - 4));
  }
  for (int y = 0; y < 128; ++y)
    assert(!lit(chart, 7, y));
  state.haveSample = true;
  state.tick(MAX_AGE);
  real.update(state, false, start + interval + MAX_AGE, 0);
  assert(std::isnan(week.values[63]));
  char row[8];
  temperature(row, week.values[63]);
  assert(!strcmp(row, "--"));
  temperature(row, week.values[62]);
  assert(!strcmp(row, "-10.0"));
  state.cfg.rom[4] = 43;
  real.update(state, false, start + interval * 2, 0);
  for (auto value : week.values)
    assert(std::isnan(value));
}
