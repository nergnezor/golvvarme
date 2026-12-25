#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "control.h"

OneWire bus(4);
DallasTemperature sensors(&bus);

void setup() {
  Serial.begin(115200);
  sensors.begin();
  sensors.setWaitForConversion(false);
}

void loop() {
  float readings[5] = {NAN, NAN, NAN, NAN, NAN};
  sensors.requestTemperatures();
  delay(800);
  bus.reset_search();
  DeviceAddress addr;
  unsigned count = 0;
  while (bus.search(addr)) {
    if (addr[0] != 0x28 || OneWire::crc8(addr, 7) != addr[7]) continue;
    uint64_t id = 0;
    for (auto b : addr) id = (id << 8) | b;
    float t = sensors.getTempC(addr);
    Serial.printf("0x%016llX  %.2f C\n", (unsigned long long)id, t);
    ++count;
    if (uniqueRom(id))
      for (unsigned i = 0; i < 5; ++i)
        if (zones[i].rom == id) readings[i] = t;
  }
  Serial.printf("DS18B20 %u/5 | BANKPROV | inga utgångar\n", count);
  for (unsigned i = 0; i < 5; ++i) {
    Zone &z = zones[i];
    z.update(readings[i]);
    Serial.printf("IN%u %s %.2f C / %.1f C  %s\n", z.relay, z.name,
      readings[i] + z.offset, z.target,
      !uniqueRom(z.rom) ? "Kontrollera adress" : !z.valid ? "Givarfel" :
      z.valid < 2 ? "Väntar" : z.demand ? "Värmebehov" : "Av");
  }
  delay(9200);
}
