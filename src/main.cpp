#include "network.h"
#include "usb.h"
#ifdef WITH_OLED
#include "oled.h"
#endif

void setup() {
  Serial.begin(115200);
  floorctrl::migration::mode = floorctrl::migration::inspect();
  floorctrl::loadSettings();
  floorctrl::startNetwork();
#ifdef WITH_OLED
  if (floorctrl::storageOK)
    floorctrl::applyLayout(floorctrl::prefs.getString("oledPlan", ""), false);
  floorctrl::startDisplay();
#endif
  Serial.println("Golvvärme | USB JSON 115200");
}

void loop() {
  floorctrl::usb();
  floorctrl::pollNetwork();
  delay(5);
}
