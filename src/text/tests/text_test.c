#include "text_test.h"

#include <emp_internal/text.h>
#include <empennage/font.h>

#include <stdio.h>
#include <stdlib.h>

void start_text_app(int32_t width, int32_t height, float scale)
{
    const emp_test_desc_t desc = {.width = width, .height = height, .scale = scale};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0xFFFFFF), 0);
}

const lv_font_t *get_font(const char *family, uint32_t weight, int32_t size)
{
    const lv_font_t *font = NULL;
    emp_check(emp_text_font(family, weight, size, &font) == EMP_OK && font != NULL, "the font is available");
    return font;
}

lv_obj_t *add_label(const char *text, const lv_font_t *font, int32_t x, int32_t y)
{
    lv_obj_t *label = lv_label_create(emp_test_screen());
    lv_obj_remove_style_all(label);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x000000), 0);
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    return label;
}

int32_t measure(const char *text, const lv_font_t *font)
{
    lv_point_t size = {0};
    lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

const char *font_path(const char *name)
{
    static char path[1024];
    (void)snprintf(path, sizeof(path), "%s/%s", TEST_FONT_DIR, name);
    return path;
}

emp_result_t add_font_file(const char *family, const char *name, bool fallback)
{
    return emp_font_add(&(emp_font_desc_t){.family = family, .path = font_path(name), .fallback = fallback});
}

uint8_t *read_file(const char *path, size_t *size)
{
    enum { SIZE_LIMIT = 2 * 1024 * 1024 };
    uint8_t *data = malloc(SIZE_LIMIT);
    FILE *file = fopen(path, "rb");
    *size = data != NULL && file != NULL ? fread(data, 1, SIZE_LIMIT, file) : 0U;
    if (file != NULL) {
        (void)fclose(file);
    }
    emp_check(*size > 0U && *size < SIZE_LIMIT, "the test reads the font file");
    return data;
}
