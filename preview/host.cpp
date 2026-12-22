// One input sample in, one 360 x 360 RGB565 frame out.
#include "dial.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#ifdef DIAL_MIRROR
namespace app { bool mirror(const char *snapshot); }
#endif

using Frame = std::array<uint16_t, 360 * 360>;
static Frame lcd, black;
static uint32_t now = 1;
static lv_display_t *display;
static bool lit = false;
static unsigned flushes = 0;

static void capture(lv_display_t *d, const lv_area_t *area, uint8_t *pixels) {
  const auto *src = reinterpret_cast<uint16_t *>(pixels);
  for (int y = area->y1; y <= area->y2; ++y) {
    const int width = lv_area_get_width(area);
    std::copy_n(src, width, lcd.begin() + 360 * y + area->x1);
    src += width;
  }
  ++flushes;
  lv_display_flush_ready(d);
}

void dial::dark() { lit = false; }
void dial::showFrame() { lv_refr_now(display); lit = true; }
void dial::buzz() {}
void dial::setBrightness(int) {}

int main() {
  lv_init();
  lv_tick_set_cb([]() { return now; });
  display = lv_display_create(360, 360);
  alignas(64) static uint16_t buf1[360 * 60], buf2[360 * 60];
  lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(display, buf1, buf2, sizeof(buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, capture);
  app::begin();
  lv_obj_update_layout(lv_screen_active());
  lv_obj_invalidate(lv_screen_active());
  dial::showFrame();
  if (!flushes) {
    std::fprintf(stderr, "LVGL did not draw the first frame. Check lv_conf.h.\n");
    return 1;
  }
  unsigned dt;
#ifdef DIAL_MIRROR
  char state[96];
  while (std::scanf("%u %95[^\n]", &dt, state) == 2) {
    now += dt;
    if (!app::mirror(state)) return 2;
#else
  int x, y, down, clicks;
  while (std::scanf("%u %d %d %d %d", &dt, &x, &y, &down, &clicks) == 5) {
    now += dt;
    app::step({now, x, y, down != 0, clicks});
#endif
    lv_timer_handler();
    lv_refr_now(display);
    const auto &frame = lit ? lcd : black;
    std::fwrite(frame.data(), sizeof(uint16_t), frame.size(), stdout);
    std::fflush(stdout);
  }
}
