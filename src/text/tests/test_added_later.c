/* An app adds a font while labels are visible. The labels then use the font, and LVGL measures them again. */

#include "text_test.h"

#define MIDDLE "\xE4\xB8\xAD" /* U+4E2D. Only symbols.otf has it. */

static int32_t get_width(lv_obj_t *label)
{
    emp_check(emp_test_run(0) == EMP_OK, "LVGL draws a frame");
    return lv_obj_get_width(label);
}

int main(void)
{
    start_text_app(200, 110, 1.0f);
    const lv_font_t *inter = get_font("Inter", 400, 40);
    const lv_font_t *blocks = get_font("Blocks", 400, 40); /* The family does not exist yet. */
    lv_obj_t *missing = add_label(MIDDLE, inter, 4, 0);
    lv_obj_t *unknown = add_label("AA", blocks, 60, 0);
    emp_check(get_width(missing) != 40, "the character is not available");
    emp_check(get_width(unknown) == measure("AA", inter), "the unknown family uses Inter");

    /* A label can also get the font from its parent. */
    lv_obj_set_style_text_font(emp_test_screen(), inter, 0);
    lv_obj_t *inherited = lv_label_create(emp_test_screen());
    lv_label_set_text(inherited, MIDDLE MIDDLE);
    lv_obj_set_pos(inherited, 4, 50);
    emp_check(get_width(inherited) != 80, "the character is not available in the other label");

    emp_check(add_font_file("Symbols", "symbols.otf", true) == EMP_OK, "the app adds a fallback font");
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds the family");
    emp_check(get_width(missing) == 40, "the label uses the new character");
    emp_check(get_width(inherited) == 80, "the label with the font of its parent uses the new character");
    emp_check(get_width(unknown) == 2 * 32, "the label uses the new family");
    emp_check(get_font("Inter", 400, 40) == inter && get_font("Blocks", 400, 40) == blocks,
              "the fonts are the same objects");
    emp_check_image("added_later");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
