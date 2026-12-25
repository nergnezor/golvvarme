#pragma once
#include "pump.h"

namespace floorctrl {
// Preserve the original ESP32 NVS layout, including alignment.
struct Settings {
  uint32_t version = 1;
  uint64_t rom[N] = {};
  float target[N] = {}, offset[N] = {};
  bool enabled[N] = {};
  bool managed = false;
  uint32_t seconds = 180;
};

struct Batch {
  static constexpr unsigned capacity = 12;
  uint64_t seen[capacity] = {};
  float measured[capacity] = {};
  unsigned found = 0;
  bool extra = false;
  void add(uint64_t id, float t) {
    for (unsigned i = 0; i < found; i++)
      if (seen[i] == id) {
        extra = true;
        return;
      }
    if (found == capacity) {
      extra = true;
      return;
    }
    seen[found] = id;
    measured[found++] = t;
  }
  float lookup(uint64_t id) const {
    if (id && !extra)
      for (unsigned i = 0; i < found; i++)
        if (seen[i] == id)
          return measured[i];
    return NAN;
  }
};

inline bool check(const Settings &s, bool complete, bool (*validId)(uint64_t)) {
  if (s.version != 1 || s.seconds < 30 || s.seconds > 900)
    return false;
  for (unsigned i = 0; i < N; i++) {
    if (!targetOK(s.target[i]) || !offsetOK(s.offset[i]))
      return false;
    if (!s.rom[i] && !complete)
      continue;
    if (!validId(s.rom[i]))
      return false;
    for (unsigned j = 0; j < i; j++)
      if (s.rom[j] == s.rom[i])
        return false;
  }
  return true;
}

struct Controller {
  Settings cfg;
  Zone zones[N] = {};
  Batch batch;
  Outputs out;
  uint32_t lastSample = 0;
  bool armed = false, watchdogOK = false, haveSample = false;
  bool fresh(uint32_t now) const { return haveSample && now - lastSample < MAX_AGE; }
  float temperature(unsigned i) const {
    return zones[i].valid ? batch.lookup(cfg.rom[i]) + cfg.offset[i] : NAN;
  }
  void configure(const Settings &next, bool clear = false) {
    for (unsigned i = 0; i < N; i++) {
      auto &z = zones[i];
      if (clear || z.rom != next.rom[i] || z.offset != next.offset[i] ||
          cfg.enabled[i] != next.enabled[i])
        z.update(NAN);
      z.rom = next.rom[i];
      z.offset = next.offset[i];
      z.target = next.target[i];
    }
    cfg = next;
  }
  void tick(uint32_t now) {
    if (haveSample && !fresh(now)) {
      haveSample = false;
      for (auto &z : zones)
        z.update(NAN);
    }
    out.tick(now, lastSample, armed && watchdogOK && haveSample, cfg.managed, cfg.seconds * 1000,
             cfg.enabled, zones);
  }
  void accept(const Batch &b, uint32_t now) {
    tick(now);
    batch = b;
    lastSample = now;
    haveSample = true;
    for (auto &z : zones)
      z.update(batch.lookup(z.rom));
    tick(now);
  }
  bool ready(uint32_t now) const {
    if (!watchdogOK || !fresh(now) || batch.found != N || batch.extra)
      return false;
    for (auto &z : zones)
      if (z.valid < 2)
        return false;
    return true;
  }
};
} // namespace floorctrl
