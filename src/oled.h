#pragma once
#include "app.h"
#include "web_plan.h"
#include "display_rows.h"
#include <SSD1306Ascii.h>
#include <Wire.h>

namespace floorctrl {

bool oledWrite(uint8_t control, const uint8_t *bytes, size_t count) {
  Wire.beginTransmission(0x3c);
  Wire.write(control);
  const size_t written = Wire.write(bytes, count);
  const uint8_t error = Wire.endTransmission();
  if (error || written != count) {
    Serial.printf("OLED I2C error %u, %u/%u bytes\n", error, unsigned(written), unsigned(count));
    return false;
  }
  return true;
}

bool refreshDisplay() {
  static bool initialized;
  if (!initialized && !oledWrite(0, Adafruit128x64init, sizeof Adafruit128x64init))
    return false;
  const uint8_t window[] = {
      SSD1306_DEACTIVATE_SCROLL, SSD1306_MEMORYMODE, 0, 0x21, 0, 127, 0x22, 0, 7};
  if (!initialized && !oledWrite(0, window, sizeof window)) {
    initialized = false;
    return false;
  }
  static Frame frame;
  memset(frame, 0, sizeof frame);
  static History history;
  const uint32_t now = clockMs();
  const auto state = runtime.snapshot();
  const bool demo = showDemo(state, demoRequested);
  const float hour = demoHour();
  history.update(state, demo, now, hour);
  label(frame, 0, 0, demo ? "DEMO" : state.armed ? "DRIFT" : "STOPP", newbasic3x5);
  if(now%20000>=10000){
    label(frame,19,0,"-7D",newbasic3x5);
    label(frame,34,0,"--MAL",newbasic3x5);
    label(frame,56,0,"NU",newbasic3x5);
    renderWeek(frame,state,history,newbasic3x5);
  } else renderPlan(frame, state, history, currentLayout(), newbasic3x5, now);
  if (!initialized) {
    const uint8_t command[] = {SSD1306_SETCONTRAST, 127};
    if (!oledWrite(0, command, sizeof command))
      return false;
    displayContrast = 127;
  }
  if (!oledWrite(0x40, frame, sizeof frame)) {
    initialized = false;
    return false;
  }
  static_assert(sizeof mirror == sizeof frame, "OLED frame size");
  const auto sent = clockMs();
  portENTER_CRITICAL(&mirrorLock);
  memcpy(mirror, frame, sizeof mirror);
  for (unsigned i = 0; i < N; ++i)
    memcpy(weekData[i], history.weeks[i].values, sizeof weekData[i]);
  mirrorTime = sent;
  mirrorOK = true;
  portEXIT_CRITICAL(&mirrorLock);
  initialized = true;
  return true;
}

void displayTask(void *) {
  TickType_t next = xTaskGetTickCount();
  unsigned phase = 0;
  for (;;) {
    const bool ok = refreshDisplay();
    if (ok)
      ++displayFrames;
    else {
      portENTER_CRITICAL(&mirrorLock);
      mirrorOK = false;
      portEXIT_CRITICAL(&mirrorLock);
      ++displayErrors;
    }
    phase = (phase + 1) % 3;
    const TickType_t ticks = ok ? (phase ? 33 : 34) : 1000;
    if (xTaskDelayUntil(&next, pdMS_TO_TICKS(ticks)) == pdFALSE) {
      ++displayLate;
      if (xTaskGetTickCount() - next > ticks)
        next = xTaskGetTickCount();
      vTaskDelay(1);
    }
  }
}

void startDisplay() {
  if (Wire.setBufferSize(1025) < 1025 || !Wire.begin(5, 4, 400000))
    return;
  Wire.setTimeOut(55);
  if (xTaskCreatePinnedToCore(displayTask, "oled", 6144, nullptr, 2, nullptr, 1) != pdPASS)
    Serial.println("OLED task failed");
}
} // namespace floorctrl
