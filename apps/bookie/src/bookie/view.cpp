#include "view.h"
#include <cstdio>
#include <cmath>

extern "C" {
LV_FONT_DECLARE(bb_title_34);
LV_FONT_DECLARE(bb_title_30);
LV_FONT_DECLARE(bb_bold_11);
LV_FONT_DECLARE(bb_bold_14);
LV_FONT_DECLARE(bb_bold_16);
LV_FONT_DECLARE(bb_bold_17);
LV_FONT_DECLARE(bb_bold_20);
LV_FONT_DECLARE(bb_bold_23);
LV_FONT_DECLARE(bb_bold_25);
LV_FONT_DECLARE(bb_regular_15);
LV_IMAGE_DECLARE(bb_fox);
LV_IMAGE_DECLARE(bb_frog);
LV_IMAGE_DECLARE(bb_rabbit);
LV_IMAGE_DECLARE(bb_trophy);
LV_IMAGE_DECLARE(bb_silver);
LV_IMAGE_DECLARE(bb_bronze);
LV_IMAGE_DECLARE(bb_background);
LV_IMAGE_DECLARE(bb_coin);
LV_IMAGE_DECLARE(bb_eye);
LV_IMAGE_DECLARE(bb_arrow);
#ifdef BOOKIE_LAUNCHER
LV_FONT_DECLARE(bb_title_51);
LV_IMAGE_DECLARE(bb_mascot);
LV_IMAGE_DECLARE(bb_title_coin);
#endif
}

namespace bookie {
namespace {
constexpr uint32_t cream = 0xfff5dc, gold = 0xffca56;
constexpr uint32_t colors[] = {0xff8878, 0x67dcb0, 0x88baff};
const lv_image_dsc_t *const animals[] = {&bb_fox, &bb_frog, &bb_rabbit};
const lv_image_dsc_t *const places[] = {&bb_trophy, &bb_silver, &bb_bronze};
constexpr int ringRadius = 175, ringWidth = 6, ringStart = 270;  // Twelve o'clock
enum Align { Left, Center, Right };

struct Canvas {
  lv_layer_t *layer;

  bool visible(int y, int h) const {
    return y <= layer->phy_clip_area.y2 && y + h > layer->phy_clip_area.y1;
  }

  void image(const lv_image_dsc_t &asset, int x, int y) const {
    if (!visible(y, asset.header.h)) return;
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = &asset;
    lv_area_t area{x, y, x + asset.header.w - 1, y + asset.header.h - 1};
    lv_draw_image(layer, &d, &area);
  }

  void box(int x, int y, int w, int h, int radius, uint32_t color,
           int opacity = 255, int borderOpacity = 0) const {
    if (!visible(y, h) || w <= 0) return;
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = radius;
    d.bg_color = d.border_color = lv_color_hex(color);
    d.bg_opa = opacity;
    d.border_width = borderOpacity ? 1 : 0;
    d.border_opa = borderOpacity;
    lv_area_t area{x, y, x + w - 1, y + h - 1};
    lv_draw_rect(layer, &d, &area);
  }

  // Handoff positions are baselines. Keep lv_font_conv's 1/16 pixel advances
  // until placement so tracking and long headings don't accumulate rounding.
  // All strings use ASCII plus the Latin-1 multiplication sign (U+00D7).
  void text(const lv_font_t &font, const char *str, int x, int baseline,
            uint32_t ink = cream, Align align = Center, int tracking = 0,
            bool goldDigits = false) const {
    const int top = baseline - font.line_height + font.base_line;
    if (!visible(top, font.line_height)) return;
    const auto &metrics = *static_cast<const lv_font_fmt_txt_dsc_t *>(font.dsc);
    int advance[32], len = 0, width = 0;
    for (; str[len] && len < 32; ++len) {
      lv_font_glyph_dsc_t glyph{};
      const auto code = uint8_t(str[len]);
      if (!lv_font_get_glyph_dsc(&font, &glyph, code, 0)) return;
      advance[len] = metrics.glyph_dsc[glyph.gid.index].adv_w + tracking;
      if (str[len + 1])
        advance[len] += 16 * (lv_font_get_glyph_width(&font, code, uint8_t(str[len + 1])) - glyph.adv_w);
      width += advance[len];
    }
    width -= tracking;
    int cursor = 16 * x - (align == Left ? 0 : align == Center ? width / 2 : width);
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.font = &font;
    for (int i = 0; i < len; ++i) {
      if (str[i] != ' ') {
        d.color = lv_color_hex(goldDigits && str[i] >= '0' && str[i] <= '9' ? gold : ink);
        lv_point_t point{(cursor + 8) / 16, top};
        lv_draw_character(layer, &d, &point, uint8_t(str[i]));
      }
      cursor += advance[i];
    }
  }

  void player(int id, const char *name, int x, int y, int glow = 0) const {
    if (name[1]) {  // Short labels supplied by a host with named players.
      box(x - 34, y - 5, 11, 11, 6, colors[id]);
      text(bb_bold_20, name, x - 16, y + 7, cream, Left);
      return;
    }
    if (glow) box(x - 25, y - 25, 50, 50, 25, gold, glow / 4, glow);
    image(*animals[id], x - 20, y - 20);
    // Retain the original seat and colour in a small, high-contrast badge.
    box(x + 7, y + 2, 21, 21, 11, 0x15191f);
    box(x + 9, y + 4, 17, 17, 9, colors[id]);
    text(bb_bold_11, name, x + 17, y + 16, 0x11151c);
  }

  void hold(int x, const char *label, int sweep) const {
    box(x, 296, 44, 20, 6, gold, 0, 255);
    text(bb_bold_11, "HOLD", x + 22, 310, gold, Center, 7);
    text(bb_bold_17, label, x + 52, 312, gold, Left, -3);
    if (sweep < 0) return;

    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.center = {180, 180};
    arc.radius = ringRadius;
    arc.width = ringWidth;
    arc.color = lv_color_hex(0x494238);
    arc.start_angle = ringStart;
    arc.end_angle = ringStart + 360;
    lv_draw_arc(layer, &arc);
    if (sweep > 0) {
      arc.color = lv_color_hex(gold);
      arc.end_angle = ringStart + sweep;
      arc.rounded = true;
      lv_draw_arc(layer, &arc);
    }
  }

  void price(int x, int y, int chips, bool selected) const {
    static const char *const odds[] = {"0.4\xd7", "0.6\xd7", "0.8\xd7", "1\xd7",
                                        "1.2\xd7", "1.4\xd7", "1.6\xd7"};
    if (selected) box(x - 35, y - 22, 70, 45, 10, gold);
    text(bb_bold_23, odds[chips - 2], x, y, selected ? 0x11151c : cream, Center, -10);
    char count[] = "0 chips";
    count[0] += chips;
    text(bb_regular_15, count, x, y + 17, selected ? 0x443114 : 0xbfc6d1);
  }

  void edit(const View &view, const Round &round) const {
    text(bb_title_34, "SET ODDS", 180, 64);
    text(bb_bold_16, "Player", 67, 92, 0xbdc4cf, Left);
    text(bb_bold_16, "1st", 186, 92, 0xbdc4cf);
    text(bb_bold_16, "2nd", 267, 92, 0xbdc4cf);
    for (int id = 0; id < 3; ++id) {
      const int y = 128 + 59 * id;
      const bool selected = id == round.active();
      if (selected) box(47, y - 29, 266, 58, 13, gold, 21, 160);
      player(id, view.labels[id], 94, y);
      price(186, y, round.offers()[id], selected);
      price(267, y, 10 - round.offers()[id], false);
    }
    hold(111, "Lock odds", view.controls.holdDegrees());
  }

  void finish(const View &view, const Round &round) const {
    const bool revealed = round.stage() == Stage::Payouts;
    Awards awards{};
    if (revealed) {
      awards = round.payouts();
      char heading[32];
      snprintf(heading, sizeof heading, "BOOKIE KEEPS %d CHIP%s",
               awards.kept, awards.kept == 1 ? "" : "S");
      text(bb_bold_14, "FINAL PAYOUTS", 180, 45, gold, Center, 24);
      text(bb_title_30, heading, 180, 85, cream, Center, 0, true);
      hold(106, "Next round", view.controls.holdDegrees());
    } else {
      text(bb_bold_14, "FINISH ORDER", 180, 45, gold, Center, 24);
      text(bb_title_34, "ODDS LOCKED", 180, 85);
      image(bb_eye, 137, 296);
      text(bb_bold_17, "Reveal", 164, 312, gold, Left);
    }
    // Places, amounts and touch targets stay anchored while the players pass.
    for (int row = 0; row < 3; ++row) {
      const int y = 129 + 60 * row;
      image(*places[row], 51, y - 16);
      if (row) {
        box(48, y - 31, 264, 1, 0, 0xffffff, 33);
        image(bb_arrow, 261, y - 23);
      }
      if (revealed) {
        char chips[] = {char('0' + awards.chips[row]), 0};
        text(bb_bold_25, chips, 221, y + 9, cream, Right);
        image(bb_coin, 226, y - 9);
      }
    }

    // Draw the promoted player last. Two opposite arcs keep both faces visible
    // at the crossing. The highlight lingers briefly after landing.
    int dx = 0, dy = 0, glow = 0;
    if (view.promotedRow >= 0) {
      const float t = fminf(1, float(view.swapMs) / View::TravelMs);
      const float eased = t * t * (3 - 2 * t);
      dx = lroundf(29 * sinf(3.14159265f * eased));
      dy = lroundf(60 * (1 - eased));
      glow = view.swapMs <= View::TravelMs ? 230 :
             230 * (View::SwapMs - view.swapMs) / (View::SwapMs - View::TravelMs);
    }
    for (int row = 2; row >= 0; --row) {
      const int id = round.order()[row];
      const int direction = row == view.promotedRow ? 1 : row == view.promotedRow + 1 ? -1 : 0;
      const int x = view.labels[id][1] ? 127 : 134;
      player(id, view.labels[id], x + direction * dx, 129 + 60 * row + direction * dy,
             direction == 1 ? glow : 0);
    }
  }

#ifdef BOOKIE_LAUNCHER
  void launcher() const {
    for (int i = 0; i < 120; ++i) {
      const double t = i * 3.14159265 / 60;
      lv_draw_line_dsc_t d;
      lv_draw_line_dsc_init(&d);
      d.color = lv_color_hex(0xe5d29e);
      d.opa = 122;
      d.width = 2;
      d.p1.x = 180 + lround(165 * cos(t));
      d.p1.y = 180 + lround(165 * sin(t));
      d.p2.x = 180 + lround(172 * cos(t));
      d.p2.y = 180 + lround(172 * sin(t));
      lv_draw_line(layer, &d);
    }
    image(bb_mascot, 80, 48);
    box(102, 176, 53, 1, 0, gold);
    box(205, 176, 53, 1, 0, gold);
    text(bb_bold_14, "THE", 181, 182, gold, Center, 48);
    text(bb_title_51, "BLIND BOOKIE", 180, 227, cream, Center, -14);
    text(bb_title_51, "BLIND BOOKIE", 181, 227, cream, Center, -14);
    image(bb_title_coin, 118, 251);
    text(bb_bold_17, "16-chip pot", 145, 268, gold, Left);
  }
#endif
};

void swapFrame(void *context, int32_t elapsed) {
  auto &view = *static_cast<View *>(context);
  const int y = 129 + 60 * view.promotedRow;
  view.swapMs = elapsed;
  if (elapsed >= View::SwapMs) view.promotedRow = -1;
  // Update just the two moving identities on the DMA display.
  const lv_area_t players{84, y - 26, 191, y + 85};
  lv_obj_invalidate_area(lv_screen_active(), &players);
}
}  // namespace

void View::draw(lv_layer_t *layer) const {
  Canvas canvas{layer};
  canvas.image(bb_background, 0, 0);
#ifdef BOOKIE_LAUNCHER
  if (title) return canvas.launcher();
#endif
  const auto &round = controls.game();
  if (round.stage() == Stage::Edit) canvas.edit(*this, round);
  else canvas.finish(*this, round);
}

void View::attach() {
#if LV_USE_PERF_MONITOR
  lv_sysmon_hide_performance(lv_display_get_default());
#endif
  lv_obj_t *screen = lv_screen_active();
  lv_obj_set_scrollable(screen, false);
  lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
  lv_obj_add_event_cb(screen, [](lv_event_t *e) {
    static_cast<View *>(lv_event_get_user_data(e))->draw(lv_event_get_layer(e));
  }, LV_EVENT_DRAW_MAIN, this);
}

void View::invalidate(Refresh change) {
  if (change == Refresh::None) return;
  if (change != Refresh::Ring) {
    // A rapid second tap starts from the last committed order. Reveal or a
    // stage transition immediately settles any animation, without queued taps.
    if (promotedRow >= 0) lv_anim_delete(this, swapFrame);
    promotedRow = -1;
    if (change == Refresh::MoveSecond || change == Refresh::MoveThird) {
      promotedRow = change == Refresh::MoveSecond ? 0 : 1;
      lv_anim_t anim;
      lv_anim_init(&anim);
      lv_anim_set_var(&anim, this);
      lv_anim_set_exec_cb(&anim, swapFrame);
      lv_anim_set_duration(&anim, SwapMs);
      lv_anim_set_values(&anim, 0, SwapMs);
      if (!lv_anim_start(&anim)) promotedRow = -1;
    }
  }
  const int sweep = controls.holdDegrees();
  if (change == Refresh::Ring && lastSweep >= 0 && sweep > lastSweep) {
    // The track is already visible. Transfer only the moving tip and new segment.
    lv_area_t dirty;
    lv_draw_arc_get_area(180, 180, ringRadius, ringStart + lastSweep,
                         ringStart + sweep, ringWidth, true, &dirty);
    lv_obj_invalidate_area(lv_screen_active(), &dirty);
  } else {
    lv_obj_invalidate(lv_screen_active());
  }
  lastSweep = sweep;
}

}  // namespace bookie
