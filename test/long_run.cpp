#include "../src/controller.h"
#include <cassert>
#include <cstdio>
using namespace floorctrl;
int main() {
  Settings cfg;
  cfg.managed = true;
  Controller c;
  for (unsigned i = 0; i < N; i++) {
    cfg.enabled[i] = true;
    cfg.rom[i] = i + 1;
    cfg.target[i] = 21;
  }
  c.configure(cfg, true);
  c.armed = true;
  c.watchdogOK = true;
  unsigned counts[N] = {};
  unsigned run = 0;
  for (uint64_t ms = 0; ms < 60ULL * 86400000; ms += 10000) {
    Batch b;
    for (unsigned i = 0; i < N; i++)
      if ((ms / 10000 + i) % 73)
        b.add(i + 1, ((ms / 10000 + i * 11) % 120) < 70 ? 20 : 22);
    c.accept(b, (uint32_t)ms);
    bool expected = false;
    for (unsigned i = 0; i < N; i++) {
      assert(isfinite(b.lookup(i + 1)) || !c.out.valve[i]);
      counts[i] = c.out.valve[i] ? counts[i] + 1 : 0;
      expected |= counts[i] >= 19;
    }
    assert(c.out.pump == expected);
    run++;
  }
  printf("%u samples, rollover OK\n", run);
}
