/* A character that the font does not have comes from a fallback font. If no font has it, a rectangle is visible. */

#include "text_test.h"

#define MIDDLE "\xE4\xB8\xAD"      /* U+4E2D. Only symbols.otf has it. */
#define UNKNOWN "\xF0\x9F\x9A\x81" /* U+1F681. No font has it. */
#define E_ACUTE "\xC3\xA9"          /* U+00E9. Inter has it, and the test fonts do not. */

static void check_widths(void)
{
    const lv_font_t *inter = get_font("Inter", 400, 100);
    const lv_font_t *blocks = get_font("Blocks", 400, 100);
    emp_check(measure(MIDDLE, inter) == 100, "Inter uses the fallback font of the app");
    emp_check(measure(MIDDLE, blocks) == 100, "a font of the app uses the fallback font of the app");
    emp_check(measure(E_ACUTE, blocks) == measure(E_ACUTE, inter), "Inter supplies the other characters");
    emp_check(measure(UNKNOWN, blocks) == measure(UNKNOWN, inter) && measure(UNKNOWN, inter) > 20,
              "an unknown character has a visible size");

    emp_check(measure("A\xE2\x80\x8B" "B", inter) == measure("A", inter) + measure("B", inter),
              "a zero width space has no width");
    emp_check(measure("H\xEF\xB8\x8F" "H", inter) == measure("HH", inter), "a variation selector has no width");
}

int main(void)
{
    start_text_app(180, 150, 1.0f);
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds a font");
    emp_check(add_font_file("Symbols", "symbols.otf", true) == EMP_OK, "the app adds a fallback font");
    check_widths();

    const lv_font_t *inter = get_font("Inter", 400, 24);
    const lv_font_t *blocks = get_font("Blocks", 400, 24);
    (void)add_label("a" MIDDLE "b fallback", inter, 4, 0);
    (void)add_label("a" UNKNOWN "b missing", inter, 4, 30);
    (void)add_label("AB" MIDDLE "AB" UNKNOWN "AB", blocks, 4, 60);
    (void)add_label("A" E_ACUTE "B Inter", blocks, 4, 90);
    (void)add_label(LV_SYMBOL_OK " LVGL " LV_SYMBOL_DOWN, inter, 4, 120);
    emp_check_image("fallback");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
