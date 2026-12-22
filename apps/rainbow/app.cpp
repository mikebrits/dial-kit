#include "ui.h"
#include "link.h"
#include "src/cat.h"
#include "src/model.h"

namespace app {
const char *name() { return "Rainbow Cat"; }
static Scores scores;
static lv_obj_t *cat, *number, *caption;
static const ui::Button reset{276};

static void refresh() {
  static int shown = -1, value = -1;
  if (shown != scores.player) {
    shown = scores.player;
    lv_image_set_src(cat, &art::catImg[shown]);
    lv_label_set_text_fmt(caption, "PLAYER %d", shown + 1);
  }
  if (value != scores.count[shown]) {
    value = scores.count[shown];
    lv_label_set_text_fmt(number, "%d", value);
  }
}

void begin() {
  ui::background(0x19162f);
  const uint32_t colors[] = {0xff7791, 0xffb766, 0xffe575, 0x85edb5, 0x74d6ff, 0xb393fc};
  for (int i = 0; i < 6; ++i) {
    auto *arc = ui::ring(colors[i]);
    lv_arc_set_rotation(arc, 129 + i * 48);
    lv_arc_set_bg_angles(arc, 0, 42);
    lv_arc_set_value(arc, 100);
  }
  art::buildCatImage(0);
  art::buildCatImage(1);
  cat = lv_image_create(lv_screen_active());
  lv_obj_align(cat, LV_ALIGN_CENTER, 0, -103);
  caption = ui::label("", 123, &lv_font_montserrat_16, 0xffda94);
  number = ui::label("", 171, &lv_font_montserrat_48);
  ui::label("Tap cat to switch", 216, &lv_font_montserrat_16, 0xd1c4f8);
  reset.draw("RESET", 0xffda94);
  refresh();
}

void step(const dial::Input &in) {
  static bool down = false;
  const bool tap = in.down && !down;
  down = in.down;
  scores.apply(in.clicks, tap ? in.x : -1, tap ? in.y : -1);
  dial::pollLink(scores);
  refresh();
}

// The browser host renders the device snapshot with exactly the same widgets.
bool mirror(const char *snapshot) {
  if (!scores.restore(snapshot)) return false;
  refresh();
  return true;
}
}
