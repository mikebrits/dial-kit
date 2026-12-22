#pragma once

#include <lvgl.h>
#include "input.h"

namespace bookie {

struct View {
  const Controls &controls;
  const char *labels[3] = {"A", "B", "C"};
#ifdef BOOKIE_LAUNCHER
  bool title = false;  // Only for hosts with a launcher and the fixture gallery.
#endif

  void attach();
  void invalidate(Refresh change);
  void draw(lv_layer_t *layer) const;
  int lastSweep = -1;

  // The round commits the swap on release. Only the visual transition is timed.
  static constexpr int TravelMs = 360;
  static constexpr int SwapMs = TravelMs + 180;
  int promotedRow = -1;
  int swapMs = 0;
};

}  // namespace bookie
