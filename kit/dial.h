#pragma once
#include <stdint.h>
#include <lvgl.h>

namespace dial {
struct Input {
  uint32_t ms;      // Time since boot. Use unsigned differences for timers.
  int x, y;         // Screen pixels, valid while down is true.
  bool down;
  int32_t clicks;   // Signed change since the previous sample, clockwise positive.
};
void buzz();
void setBrightness(int percent);  // 5..100
void dark();
void showFrame();                // Finish drawing before switching the backlight on.
}

namespace app {
const char *name();
void begin();
void step(const dial::Input &input);
}
