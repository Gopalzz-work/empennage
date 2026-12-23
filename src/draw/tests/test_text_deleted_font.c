/* An app deletes a font and makes a new one. The new font can have the address of the old font and the same glyph
 * numbers, but the text must show the new images. */

#include "app_font.h"

#include <empennage/testkit.h>
#include <lvgl.h>

static lv_obj_t *add_label(const app_font_t *font)
{
    lv_obj_t *label = lv_label_create(emp_test_screen());
    lv_obj_remove_style_all(label);
    lv_obj_set_style_text_font(label, &font->lvgl, 0);
    lv_obj_set_style_text_color(label, lv_color_black(), 0);
    lv_label_set_text(label, "ABGH");
    return label;
}

/* The widget is deleted before its font. The new font has the same address. */
static void check_new_font(const app_font_t *new_font, const char *image)
{
    static app_font_t font;
    font = *new_font;
    app_font_init(&font);
    lv_obj_t *label = add_label(&font);
    emp_check_image(image);
    lv_obj_delete(label);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame without the font");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 4 * APP_FONT_CELL, .height = APP_FONT_CELL}) == EMP_OK,
              "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);

    check_new_font(&(app_font_t){.image_size = APP_FONT_CELL, .bar_height = 12}, "text_first_font");
    check_new_font(&(app_font_t){.image_size = APP_FONT_CELL, .bar_height = 4}, "text_new_images");
    check_new_font(&(app_font_t){.image_size = APP_FONT_CELL, .bar_height = 4, .shift = 8}, "text_new_positions");
    check_new_font(&(app_font_t){.image_size = 36, .bar_height = 8}, "text_new_size");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
