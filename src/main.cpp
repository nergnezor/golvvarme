#include "network.h"
#include "usb.h"

void setup() {
  Serial.begin(115200);
  floorctrl::loadSettings();
  floorctrl::startNetwork();
  Serial.println("Golvvärme | USB JSON 115200");
}

void loop() {
  floorctrl::usb();
  floorctrl::pollNetwork();
  delay(5);
}
