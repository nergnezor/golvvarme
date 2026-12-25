#include "../src/control.h"
#include <cassert>
int main() {
  assert(!uniqueRom(0));
  Zone &z = zones[0];
  z.rom = 42;
  assert(uniqueRom(42));
  zones[1].rom = 42;
  assert(!uniqueRom(42));
  float faults[] = {85, -127, NAN};
  for (float fault : faults) {
    z.update(20.5); assert(!z.demand);
    z.update(20.5); assert(z.demand);
    z.update(21); assert(z.demand);
    z.update(21.5); assert(!z.demand);
    z.update(19); assert(z.demand);
    z.update(fault); assert(!z.demand && z.valid == 0);
  }
  z.offset = 1;
  z.update(20); z.update(20); assert(!z.demand);
}
