#pragma once
#include "dial.h"

namespace ui {
constexpr uint32_t mint = 0x76f4c0, ink = 0x10192a, white = 0xf5faff, muted = 0x9baecc;

inline void background(uint32_t color = ink) {
  lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(color), 0);
  lv_obj_set_scrollable(lv_screen_active(), false);
}

// Centre horizontally. All y coordinates are measured from the top.
inline lv_obj_t *label(const char *text, int y, const lv_font_t *font, uint32_t color = white) {
  auto *obj = lv_label_create(lv_screen_active());
  lv_obj_set_style_text_font(obj, font, 0);
  lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
  lv_label_set_text(obj, text);
  lv_obj_align(obj, LV_ALIGN_CENTER, 0, y - 180);
  return obj;
}

inline lv_obj_t *ring(uint32_t color = mint) {
  auto *arc = lv_arc_create(lv_screen_active());
  lv_obj_remove_style_all(arc);
  lv_obj_set_size(arc, 332, 332);
  lv_obj_center(arc);
  lv_arc_set_rotation(arc, 130);
  lv_arc_set_bg_angles(arc, 0, 280);
  lv_arc_set_range(arc, 0, 100);
  lv_obj_set_style_arc_width(arc, 10, 0);
  lv_obj_set_style_arc_width(arc, 10, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(arc, true, 0);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc, lv_color_hex(0x293952), 0);
  lv_obj_set_style_arc_color(arc, lv_color_hex(color), LV_PART_INDICATOR);
  return arc;
}

inline void animateRing(lv_obj_t *arc, int value) {
  lv_anim_delete(arc, nullptr);
  lv_anim_t animation;
  lv_anim_init(&animation);
  lv_anim_set_var(&animation, arc);
  lv_anim_set_values(&animation, lv_arc_get_value(arc), value);
  lv_anim_set_duration(&animation, 120);
  lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
  lv_anim_set_exec_cb(&animation, [](void *obj, int32_t v) {
    lv_arc_set_value(static_cast<lv_obj_t *>(obj), v);
  });
  lv_anim_start(&animation);
}

struct Button {
  int y;
  void draw(const char *text, uint32_t color = mint) const {
    auto *pill = label(text, y, &lv_font_montserrat_16, ink);
    lv_obj_set_style_bg_color(pill, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(pill, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_text_align(pill, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(pill, 148);
    lv_obj_set_style_pad_ver(pill, 16, 0);
  }
  bool contains(const dial::Input &in) const {
    return in.down && in.x >= 106 && in.x < 254 && in.y >= y - 26 && in.y < y + 26;
  }
};
}
