#pragma once
#include <cassert>
enum gpio_num_t {
  GPIO_NUM_18 = 18,
  GPIO_NUM_19 = 19,
  GPIO_NUM_21 = 21,
  GPIO_NUM_22 = 22,
  GPIO_NUM_23 = 23,
  GPIO_NUM_25 = 25
};
#define ESP_ERROR_CHECK(x) assert((x) == 0)
constexpr int GPIO_MODE_OUTPUT = 1;
static bool enabledPin[26], high[26];
static unsigned writes;
static gpio_num_t firstWrite, lastWrite;
int gpio_set_level(gpio_num_t pin, int value) {
  if (writes++ == 0)
    firstWrite = pin;
  lastWrite = pin;
  high[pin] = value;
  return 0;
}
int gpio_set_direction(gpio_num_t pin, int mode) {
  assert(mode == GPIO_MODE_OUTPUT && high[pin]);
  enabledPin[pin] = true;
  return 0;
}
