#pragma once
#include <lvgl.h>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace art {
static const char *CAT[] = {
    "..K............K..",
    ".KIK..........KIK.",
    ".KIIK........KIIK.",
    ".KIIIKKKKKKKKIIIK.",
    ".KOOOOOOOOOOOOOOK.",
    "KOOOOOOOOOOOOOOOOK",
    "KOOOOOOOOOOOOOOOOK",
    "KOOOGEOOOOOOEGOOOK",
    "KOOOGEOOOOOOEGOOOK",
    "KOOOOOOOOOOOOOOOOK",
    "KOOOOWWWNNWWWOOOOK",
    "KOOOWWWWKKWWWWOOOK",
    "KOOOWWWKWWKWWWOOOK",
    ".KOOOWWWWWWWWOOOK.",
    "..KOOOOOOOOOOOOK..",
    "...KKKKKKKKKKKK...",
};
static const int CAT_SCALE = 3, CAT_COLS = 18, CAT_ROWS = 16, WHISKER = 13;
static const int CAT_W = CAT_COLS * CAT_SCALE + 2 * WHISKER, CAT_H = CAT_ROWS * CAT_SCALE;
static const int MAX_PLAYERS = 2;
static const auto COL_TEXT = lv_color_hex(0x2a203c);
static const auto COL_WHITE = lv_color_hex(0xfffaf3);
static lv_image_dsc_t catImg[MAX_PLAYERS];
static const uint8_t FUR[MAX_PLAYERS][3] = {
    {255, 168, 88},   // ginger
    {206, 176, 236},  // lilac
};

static lv_color_t catColour(char ch, lv_color_t fur) {
  switch (ch) {
    case 'K': case 'E': return COL_TEXT;
    case 'O': return fur;
    case 'W': return COL_WHITE;                     // muzzle
    case 'I': return lv_color_make(255, 160, 195);  // inner ears
    case 'G': return lv_color_make(120, 205, 110);  // green eyes
    case 'N': return lv_color_make(255, 105, 160);  // nose
    default: return COL_WHITE;
  }
}

static void catPx(uint8_t *buf, int x, int y, lv_color_t c) {
  if (x < 0 || y < 0 || x >= CAT_W || y >= CAT_H) return;
  uint8_t *p = buf + (y * CAT_W + x) * 4;  // ARGB8888 is B, G, R, A in memory
  p[0] = c.blue;
  p[1] = c.green;
  p[2] = c.red;
  p[3] = 255;
}

static void catLine(uint8_t *buf, int x0, int y0, int x1, int y1, lv_color_t c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) {
    catPx(buf, x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

// Paint cat number idx (fur colour FUR[idx]) into catImg[idx].
static void buildCatImage(int idx) {
  lv_image_dsc_t &img = catImg[idx];
  static uint8_t pixels[MAX_PLAYERS][CAT_W * CAT_H * 4]{};
  uint8_t *buf = pixels[idx];
  memset(&img, 0, sizeof(img));
  img.header.magic = LV_IMAGE_HEADER_MAGIC;
  img.header.cf = LV_COLOR_FORMAT_ARGB8888;
  img.header.w = CAT_W;
  img.header.h = CAT_H;
  img.header.stride = CAT_W * 4;
  img.data_size = CAT_W * CAT_H * 4;
  img.data = buf;
  lv_color_t fur = lv_color_make(FUR[idx][0], FUR[idx][1], FUR[idx][2]);
  for (int r = 0; r < CAT_ROWS; r++)
    for (int c = 0; c < CAT_COLS; c++) {
      char ch = CAT[r][c];
      if (ch == '.') continue;
      for (int dy = 0; dy < CAT_SCALE; dy++)
        for (int dx = 0; dx < CAT_SCALE; dx++)
          catPx(buf, WHISKER + c * CAT_SCALE + dx, r * CAT_SCALE + dy, catColour(ch, fur));
    }
  // Whiskers, two each side, two pixels thick.
  int left = WHISKER, right = WHISKER + CAT_COLS * CAT_SCALE, y = 11 * CAT_SCALE + 1;
  for (int dy : {-4, 5})
    for (int o = 0; o < 2; o++) {
      catLine(buf, left + 9, y + o, left - 13, y + dy + o, COL_TEXT);
      catLine(buf, right - 10, y + o, right + 12, y + dy + o, COL_TEXT);
    }
}
} // namespace art
