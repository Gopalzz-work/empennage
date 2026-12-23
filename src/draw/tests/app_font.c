#include "app_font.h"

#include <string.h>

static bool get_glyph(const lv_font_t *lvgl_font, lv_font_glyph_dsc_t *glyph, uint32_t letter, uint32_t next_letter)
{
    (void)next_letter;
    const app_font_t *font = lvgl_font->dsc;
    if (letter < 'A' || letter > 'Z') {
        return false;
    }
    glyph->adv_w = APP_FONT_CELL;
    glyph->box_w = (uint16_t)font->image_size;
    glyph->box_h = (uint16_t)font->image_size;
    glyph->ofs_x = (int16_t)font->shift;
    glyph->ofs_y = (int16_t)(APP_FONT_CELL - font->image_size);
    glyph->format = LV_FONT_GLYPH_FORMAT_A8;
    glyph->gid.index = letter - 'A';
    return true;
}

static void draw_bar(uint8_t *pixels, size_t stride, int32_t y, int32_t length, int32_t height)
{
    for (int32_t row = y; row < y + height; row++) {
        (void)memset(pixels + (size_t)row * stride, 255, (size_t)length);
    }
}

static void draw_image(const lv_font_glyph_dsc_t *glyph, uint8_t *pixels, size_t stride)
{
    const app_font_t *font = glyph->resolved_font->dsc;
    const int32_t number = (int32_t)glyph->gid.index;
    for (int32_t row = 0; row < font->image_size; row++) {
        (void)memset(pixels + (size_t)row * stride, 0, (size_t)font->image_size);
    }
    draw_bar(pixels, stride, 4, 5 * (number % 6 + 1), font->bar_height);
    draw_bar(pixels, stride, 20, 5 * (number / 6 + 1), font->bar_height);
}

#if LVGL_VERSION_MAJOR >= 10
/* As in src/text/emp_text.c */
static const void *get_image(lv_font_glyph_dsc_t *glyph, lv_draw_buf_t *buffer, const lv_draw_buf_interface_t *memory)
{
    (void)memory;
    lv_draw_buf_mapping_t mapping;
    if (buffer == NULL || lv_draw_buf_map(buffer, NULL, LV_DRAW_BUF_ACCESS_WRITE, &mapping) != LV_RESULT_OK) {
        return NULL;
    }
    draw_image(glyph, mapping.data, mapping.stride);
    lv_draw_buf_unmap(&mapping);
    return buffer;
}
#else
static const void *get_image(lv_font_glyph_dsc_t *glyph, lv_draw_buf_t *buffer)
{
    if (buffer != NULL) {
        draw_image(glyph, buffer->data, buffer->header.stride);
    }
    return buffer;
}
#endif

void app_font_init(app_font_t *font)
{
    font->lvgl = (lv_font_t){
        .get_glyph_dsc = get_glyph,
        .get_glyph_bitmap = get_image,
        .line_height = APP_FONT_CELL,
        .dsc = font,
    };
}
