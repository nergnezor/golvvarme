#include "../src/controller.h"
#include <cassert>
#include <cstdlib>
#include <new>
using namespace floorctrl;

// Any C++ heap allocation during these tests is an error.
void *operator new(size_t) { std::abort(); }
void *operator new[](size_t) { std::abort(); }

static bool nonzero(uint64_t id) { return id != 0; }
int main() {
  Zone zones[N] = {};
  Zone &z = zones[0];
  z.target = 21;
  float faults[] = {85, -127, NAN};
  for (float fault : faults) {
    z.update(20.5);
    assert(!z.demand);
    z.update(20.5);
    assert(z.demand);
    z.update(21);
    assert(z.demand);
    z.update(21.5);
    assert(!z.demand);
    z.update(19);
    assert(z.demand);
    z.update(fault);
    assert(!z.demand && z.valid == 0);
  }
  z.offset = 1;
  z.update(20);
  z.update(20);
  assert(!z.demand);

  Outputs o;
  bool enabled[N] = {true, true, true, true, true};
  auto tick = [&](uint32_t t, bool armed) { o.tick(t, t, armed, true, 30000, enabled, zones); };
  zones[0].offset = 0;
  zones[0].update(18);
  zones[0].update(18);
  tick(0, false);
  assert(!o.valve[0]);
  tick(1, true);
  assert(o.valve[0] && !o.pump);
  tick(30001, true);
  assert(o.pump);
  zones[1].target = 21;
  zones[1].update(18);
  zones[1].update(18);
  tick(31000, true);
  zones[0].update(NAN);
  tick(32000, true);
  assert(!o.pump && o.valve[1]);
  tick(61000, true);
  assert(o.pump);
  o.tick(86000, 61000, true, true, 30000, enabled, zones);
  assert(!o.pump && !o.valve[1]);
  tick(UINT32_MAX - 10000, true);
  tick(20000, true);
  assert(o.pump);
  enabled[1] = false;
  tick(20001, true);
  assert(!o.pump);
  assert(!targetOK(NAN) && !targetOK(29) && !offsetOK(4));

  Settings cfg;
  Batch b;
  for (unsigned i = 0; i < N; i++) {
    cfg.rom[i] = i + 1;
    cfg.target[i] = 21;
    cfg.enabled[i] = true;
    b.add(N - i, 18);
  }
  assert(check(cfg, true, nonzero));
  Settings bad = cfg;
  bad.rom[2] = bad.rom[0];
  assert(!check(bad, true, nonzero));
  bad = cfg;
  bad.rom[0] = 0;
  assert(!check(bad, true, nonzero) && check(bad, false, nonzero));
  Controller state;
  state.configure(cfg, true);
  state.watchdogOK = true;
  state.accept(b, 0);
  assert(!state.ready(0));
  state.accept(b, 10000);
  assert(state.ready(10000) && !state.out.valve[0]);
  state.armed = true;
  state.configure(cfg, true);
  state.accept(b, 20000);
  assert(!state.out.valve[0]);
  state.accept(b, 30000);
  assert(state.out.valve[0] && !state.out.pump);
  state.tick(55000);
  assert(!state.out.valve[0] && !state.ready(55000));
  state.accept(b, 55001);
  assert(!state.out.valve[0]);
  state.accept(b, 65001);
  assert(state.out.valve[0]);
  b.measured[4] = NAN;
  state.accept(b, 75001);
  assert(!state.out.valve[0] && state.out.valve[1]);
  cfg.enabled[1] = false;
  state.configure(cfg);
  state.tick(75002);
  assert(!state.out.valve[1]);
  state.watchdogOK = false;
  state.tick(75003);
  assert(!state.out.valve[2]);
  state.watchdogOK = true;
  b.add(3, 19);
  assert(b.extra);
  state.accept(b, 80000);
  assert(!state.out.valve[2]);
  for (unsigned i = 0; i < 10000; i++) {
    state.tick(i + 80000);
    assert(!state.out.pump);
  }
}
