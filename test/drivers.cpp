#include "../src/sensors.h"
#include "../src/relays.h"
#include <cstdlib>
#include <new>
using namespace floorctrl;
void *operator new(size_t) { std::abort(); }
void *operator new[](size_t) { std::abort(); }
int main() {
  Sensors sensors;
  Batch batch;
  assert(!sensors.poll(0, batch));
  assert(!sensors.poll(799, batch));
  assert(sensors.poll(800, batch));
  assert(batch.found == 1 && validId(batch.seen[0]) && batch.measured[0] == 21.5f);
  assert(!validId(batch.seen[0] ^ 1));
  OneWire::corrupt = true;
  assert(!sensors.poll(10000, batch) && sensors.poll(10800, batch));
  assert(isnan(batch.measured[0]));
  OneWire::missing = true;
  assert(sensors.poll(20000, batch) && !batch.found);
  Relays relays;
  Outputs outputs;
  relays.write(outputs);
  assert(!writes);
  relays.prepare(false);
  assert(!enabledPin[25] && writes == 5);
  const int channels[] = {18, 19, 21, 22, 23};
  for (unsigned zone = 0; zone < N; ++zone) {
    outputs.valve[zone] = true;
    relays.write(outputs);
    for (unsigned i = 0; i < N; ++i)
      assert(enabledPin[channels[i]] && high[channels[i]] == (i != zone));
    outputs.valve[zone] = false;
    relays.write(outputs);
    for (int pin : channels)
      assert(high[pin]);
    assert(!enabledPin[25]);
  }
  relays.prepare(true);
  outputs.pump = true;
  relays.write(outputs);
  assert(lastWrite == 25 && !high[25]);
  writes = 0;
  relays.write(Outputs{});
  assert(firstWrite == 25 && high[25] && high[21]);
}
