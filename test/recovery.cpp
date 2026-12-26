#include "../src/recovery.h"
#include <cassert>
using namespace floorctrl;

int main() {
  Recovery r;
  assert(!r.button(0, true));
  assert(!r.button(6000, true));
  assert(!r.button(6001, false));
  assert(!r.button(6002, true));
  assert(!r.button(11001, true));
  assert(!r.button(11002, false));
  assert(!r.button(UINT32_MAX - 1000, true));
  assert(r.button(3999, true));
  assert(!r.button(50000, true));
  assert(!r.expired(UINT32_MAX));
  r.opened = UINT32_MAX - 1000;
  r.active = true;
  assert(!r.expired(898998));
  assert(r.expired(898999));
}
