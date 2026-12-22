/*******************************************************************************
 * Size: 11 px
 * Bpp: 4
 * Opts: --font Blind_Bookie/assets/fonts/DMSans_700Bold.ttf --size 11 --bpp 4 --format lvgl --no-compress --autohint-off --symbols HOLDABC --lv-font-name bb_bold_11 --lv-include lvgl.h -o knob-lvgl/src/bookie/assets/bb_bold_11.c
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

#ifndef BB_BOLD_11
#define BB_BOLD_11 1
#endif

#if BB_BOLD_11

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0041 "A" */
    0x0, 0xb, 0x90, 0x0, 0x0, 0x6f, 0xf2, 0x0,
    0x0, 0xcb, 0xe8, 0x0, 0x1, 0xf5, 0x9e, 0x0,
    0x7, 0xf0, 0x3f, 0x40, 0xd, 0xfe, 0xef, 0xa0,
    0x3f, 0x74, 0x4a, 0xf0, 0x9f, 0x0, 0x3, 0xf5,

    /* U+0042 "B" */
    0x2b, 0xbb, 0xa4, 0x3, 0xf9, 0x7c, 0xf3, 0x3f,
    0x40, 0x2f, 0x53, 0xf9, 0x7c, 0xc0, 0x3f, 0xba,
    0xcc, 0x13, 0xf4, 0x0, 0xf7, 0x3f, 0x63, 0x6f,
    0x73, 0xff, 0xff, 0xa0,

    /* U+0043 "C" */
    0x0, 0x7c, 0xca, 0x20, 0xa, 0xfa, 0x8e, 0xf1,
    0x3f, 0x70, 0x2, 0xd6, 0x7f, 0x10, 0x0, 0x0,
    0x7f, 0x0, 0x0, 0x0, 0x5f, 0x40, 0x0, 0x73,
    0xd, 0xe5, 0x3a, 0xf4, 0x2, 0xcf, 0xfe, 0x60,
    0x0, 0x0, 0x10, 0x0,

    /* U+0044 "D" */
    0x2b, 0xbb, 0x93, 0x0, 0x3f, 0xa9, 0xcf, 0x60,
    0x3f, 0x40, 0xa, 0xf0, 0x3f, 0x40, 0x5, 0xf3,
    0x3f, 0x40, 0x4, 0xf3, 0x3f, 0x40, 0x8, 0xf1,
    0x3f, 0x74, 0x8f, 0xa0, 0x3f, 0xff, 0xe8, 0x0,

    /* U+0048 "H" */
    0x2b, 0x20, 0x4, 0xb1, 0x3f, 0x40, 0x6, 0xf1,
    0x3f, 0x40, 0x6, 0xf1, 0x3f, 0xa8, 0x8b, 0xf1,
    0x3f, 0xca, 0xac, 0xf1, 0x3f, 0x40, 0x6, 0xf1,
    0x3f, 0x40, 0x6, 0xf1, 0x3f, 0x40, 0x6, 0xf1,

    /* U+004C "L" */
    0x2b, 0x20, 0x0, 0x3f, 0x40, 0x0, 0x3f, 0x40,
    0x0, 0x3f, 0x40, 0x0, 0x3f, 0x40, 0x0, 0x3f,
    0x40, 0x0, 0x3f, 0x52, 0x21, 0x3f, 0xff, 0xfa,

    /* U+004F "O" */
    0x0, 0x6b, 0xda, 0x30, 0x0, 0x9f, 0xa8, 0xdf,
    0x40, 0x3f, 0x70, 0x0, 0xdd, 0x7, 0xf1, 0x0,
    0x7, 0xf1, 0x7f, 0x0, 0x0, 0x6f, 0x14, 0xf4,
    0x0, 0xa, 0xe0, 0xd, 0xe5, 0x38, 0xf7, 0x0,
    0x1b, 0xff, 0xe7, 0x0, 0x0, 0x0, 0x10, 0x0,
    0x0
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 125, .box_w = 8, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 32, .adv_w = 112, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 60, .adv_w = 130, .box_w = 8, .box_h = 9, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 96, .adv_w = 124, .box_w = 8, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 128, .adv_w = 126, .box_w = 8, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 160, .adv_w = 98, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 184, .adv_w = 138, .box_w = 9, .box_h = 9, .ofs_x = 0, .ofs_y = -1}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/

static const uint16_t unicode_list_0[] = {
    0x0, 0x1, 0x2, 0x3, 0x7, 0xb, 0xe
};

/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 65, .range_length = 15, .glyph_id_start = 1,
        .unicode_list = unicode_list_0, .glyph_id_ofs_list = NULL, .list_length = 7, .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY
    }
};

/*-----------------
 *    KERNING
 *----------------*/


/*Pair left and right glyphs for kerning*/
static const uint8_t kern_pair_glyph_ids[] =
{
    1, 3,
    1, 7,
    2, 1,
    3, 1,
    4, 1,
    6, 3,
    6, 7,
    7, 1
};

/* Kerning between the respective left and right glyphs
 * 4.4 format which needs to scaled with `kern_scale`*/
static const int8_t kern_pair_values[] =
{
    -7, -7, -1, -1, -8, -11, -11, -8
};

/*Collect the kern pair's data in one place*/
static const lv_font_fmt_txt_kern_pair_t kern_pairs =
{
    .glyph_ids = kern_pair_glyph_ids,
    .values = kern_pair_values,
    .pair_cnt = 8,
    .glyph_ids_size = 0
};

/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = &kern_pairs,
    .kern_scale = 16,
    .cmap_num = 1,
    .bpp = 4,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t bb_bold_11 = {
#else
lv_font_t bb_bold_11 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 9,          /*The maximum line height required by the font*/
    .base_line = 1,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -1,
    .underline_thickness = 1,
#endif
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if BB_BOLD_11*/
