/* Kerning: some pairs of characters have a smaller distance. */

#include "text_test.h"

static int32_t get_kerning(const lv_font_t *font, uint32_t left, uint32_t right)
{
    return (int32_t)lv_font_get_glyph_width(font, left, right) - (int32_t)lv_font_get_glyph_width(font, left, 0);
}

int main(void)
{
    start_text_app(170, 110, 1.0f);
    /* The expected values come from the static files Inter-Regular.ttf, Inter-Bold.ttf and Inter-Black.ttf of Inter 4.1,
     * read with fonttools. At the size 1024, one pixel is 2 font units. */
    const lv_font_t *regular = get_font("Inter", 400, 1024);
    emp_check(get_kerning(regular, 'A', 'V') == -140 / 2, "the kerning of AV at the weight 400");
    emp_check(get_kerning(regular, 'T', 'o') == -160 / 2, "the kerning of To");
    emp_check(get_kerning(regular, 'H', 'H') == 0, "HH has no kerning");
    emp_check(get_kerning(get_font("Inter", 700, 1024), 'A', 'V') == -162 / 2, "the kerning changes with the weight");
    emp_check(get_kerning(get_font("Inter", 900, 1024), 'A', 'V') == -180 / 2, "the kerning of the weight 900");

    /* This font has the older table "kern": -200 of 1000 units for AB. */
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds a font");
    const lv_font_t *blocks = get_font("Blocks", 400, 100);
    emp_check(measure("AB", blocks) == 80 + 80 - 20, "a pair in the older table has a smaller distance");
    emp_check(measure("BA", blocks) == 80 + 80, "the opposite pair has no kerning");

    (void)add_label("AVATAR To", get_font("Inter", 400, 30), 4, 0);
    (void)add_label("AVATAR To", get_font("Inter", 700, 30), 4, 36);
    (void)add_label("AVATAR To, P.", get_font("Inter", 400, 16), 4, 80);
    emp_check_image("kerning");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
