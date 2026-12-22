#include "ui.h"

namespace app {
const char *name() { return "Hello Dial"; }

constexpr int start = 42;
int value = start;
lv_obj_t *number, *gauge;
const ui::Button reset{276};

void begin() {
  ui::background();
  gauge = ui::ring();
  lv_arc_set_value(gauge, value);
  ui::label("HELLO DIAL", 94, &lv_font_montserrat_20, ui::mint);
  number = ui::label("", 159, &lv_font_montserrat_48);
  lv_label_set_text_fmt(number, "%d", value);
  ui::label("Turn the dial", 209, &lv_font_montserrat_16, ui::muted);
  reset.draw("RESET");
}

void step(const dial::Input &in) {
  static bool wasDown = false;
  const int previous = value;
  value = (value + in.clicks % 101 + 101) % 101;
  if (!wasDown && reset.contains(in)) {
    value = start;
    dial::buzz();
  }
  wasDown = in.down;
  if (value == previous) return;
  lv_label_set_text_fmt(number, "%d", value);
  ui::animateRing(gauge, value);
}
}
