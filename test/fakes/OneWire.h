#pragma once
#include <cassert>
#include <cstdint>
#include <cstring>
struct OneWire {
  explicit OneWire(int pin) {
#ifdef WITH_OLED
    assert(pin == 27);
#else
    assert(pin == 4);
#endif
  }
  static bool corrupt, missing;
  bool pending = false, returned = false;
  static uint8_t crc8(const uint8_t *p, int n) {
    uint8_t crc = 0;
    while (n--) {
      crc ^= *p++;
      for (int i = 0; i < 8; i++)
        crc = (crc >> 1) ^ ((crc & 1) ? 0x8c : 0);
    }
    return crc;
  }
  void skip() {}
  void select(uint8_t *) {}
  bool reset() { return !missing; }
  void write(uint8_t b) { pending = b == 0x44; }
  bool read_bit() {
    bool busy = pending;
    pending = false;
    return !busy;
  }
  void reset_search() { returned = false; }
  bool search(uint8_t *id) {
    if (missing || returned)
      return false;
    returned = true;
    memset(id, 0, 8);
    id[0] = 0x28;
    id[7] = crc8(id, 7);
    return true;
  }
  void read_bytes(uint8_t *b, int n) {
    assert(n == 9);
    memset(b, 0, 9);
    b[0] = 0x58;
    b[1] = 1;
    b[4] = 0x7f;
    b[7] = 0x10;
    b[8] = crc8(b, 8) ^ uint8_t(corrupt);
  }
};
bool OneWire::corrupt = false;
bool OneWire::missing = false;
