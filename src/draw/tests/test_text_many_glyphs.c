/* One frame draws more glyphs than the glyph texture can contain. All of them must be visible. */

#include "app_font.h"

#include <empennage/testkit.h>
#include <lvgl.h>

enum {
    COLUMNS = 8,
    ROWS = 6,
    LETTERS = 24,     /* Their images have 12 million pixels. The frame shows each letter two times. */
    IMAGE_SIZE = 700, /* pixels. The glyph texture has space for 16 of these images. */
    WIDTH = COLUMNS * APP_FONT_CELL,
    HEIGHT = ROWS * APP_FONT_CELL
};

/* Each letter is in a cell that shows only the bars. The second half of the cells has the same letters again: their
 * images left the texture in the first half of the frame. */
static void add_letters(const lv_font_t *font)
{
    for (int32_t i = 0; i < COLUMNS * ROWS; i++) {
        lv_obj_t *cell = lv_obj_create(emp_test_screen());
        lv_obj_remove_style_all(cell);
        lv_obj_set_scrollable(cell, false);
        lv_obj_set_pos(cell, i % COLUMNS * APP_FONT_CELL, i / COLUMNS * APP_FONT_CELL);
        lv_obj_set_size(cell, APP_FONT_CELL, APP_FONT_CELL);
        lv_obj_t *label = lv_label_create(cell);
        lv_obj_remove_style_all(label);
        lv_obj_set_style_text_font(label, font, 0);
        lv_obj_set_style_text_color(label, lv_color_hex(i < LETTERS ? 0x1D4ED8 : 0xBE123C), 0);
        const char text[2] = {(char)('A' + i % LETTERS), '\0'};
        lv_label_set_text(label, text);
    }
}

int main(void)
{
    static app_font_t font = {.image_size = IMAGE_SIZE, .bar_height = 10};
    app_font_init(&font);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    add_letters(&font.lvgl);
    emp_check_image("text_many_glyphs");

    (void)lv_obj_invalidate(screen);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a second frame");
    emp_check_image("text_many_glyphs");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
