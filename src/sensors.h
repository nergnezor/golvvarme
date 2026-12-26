#pragma once
#include <OneWire.h>
#include "controller.h"

namespace floorctrl {
inline bool validId(uint64_t id) {
  uint8_t b[8];
  for (int j = 7; j >= 0; j--) {
    b[j] = id;
    id >>= 8;
  }
  return b[0] == 0x28 && OneWire::crc8(b, 7) == b[7];
}
class Sensors {
#ifdef WITH_OLED
  OneWire bus{27};
#else
  OneWire bus{4};
#endif
  uint32_t started = 0;
  bool scanning = false, first = true;
  float readSensor(uint8_t *a) {
    if (!bus.reset())
      return NAN;
    bus.select(a);
    bus.write(0xbe);
    uint8_t b[9];
    bus.read_bytes(b, 9);
    if (OneWire::crc8(b, 8) != b[8] || b[7] != 0x10 || (b[4] & 0x9f) != 0x1f)
      return NAN;
    float t = int16_t((b[1] << 8) | b[0]) / 16.0f;
    return t >= -10 && t <= 50 ? t : NAN;
  }

public:
  bool poll(uint32_t now, Batch &b) {
    bool ready = false;
    if (scanning) {
      if (now - started < 800)
        return false;
      ready = now - started < 10000 && bus.read_bit();
      scanning = false;
    } else {
      if (!first && now - started < 10000)
        return false;
      first = false;
      started = now;
      if (bus.reset()) {
        bus.skip();
        bus.write(0x44);
        scanning = !bus.read_bit();
        if (scanning)
          return false;
      }
    }
    b = Batch{};
    uint8_t a[8];
    bus.reset_search();
    for (unsigned tries = 0; bus.search(a); ++tries) {
      if (tries >= Batch::capacity) {
        b.extra = true;
        break;
      }
      uint64_t id = 0;
      for (auto byte : a)
        id = (id << 8) | byte;
      if (validId(id))
        b.add(id, ready ? readSensor(a) : NAN);
    }
    return true;
  }
};
} // namespace floorctrl
