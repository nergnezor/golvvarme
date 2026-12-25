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

  Outputs o;
  bool enabled[N]={true,true,true,true,true};
  auto tick=[&](uint32_t t,bool armed=true){o.tick(t,t,armed,true,30000,enabled,zones);};
  zones[0].offset=0;
  zones[0].update(18);zones[0].update(18);
  tick(0,false);assert(!o.valve[0]);
  tick(1);assert(o.valve[0] && !o.pump);
  tick(30001);assert(o.pump);
  zones[1].update(18);zones[1].update(18);tick(31000);
  zones[0].update(NAN);tick(32000);assert(!o.pump && o.valve[1]);
  tick(61000);assert(o.pump);
  o.tick(86000,61000,true,true,30000,enabled,zones);
  assert(!o.pump && !o.valve[1]);
  tick(UINT32_MAX-10000);tick(20000);assert(o.pump);
  enabled[1]=false;tick(20001);assert(!o.pump);
  assert(!targetOK(NAN) && !targetOK(29) && !offsetOK(4));
}
