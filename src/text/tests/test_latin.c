/* InterLatin.ttf gives the same glyph images and widths as InterVariable.ttf, but it has fewer characters. */

#include "text_test.h"

#include <emp_internal/text.h>

typedef struct look {
    int32_t width;
    uint32_t image_width;
    uint32_t image_height;
    int32_t left;
    int32_t top;
    uint32_t sum; /* a checksum of the pixels */
} look_t;

/* Draws one character. The next character is V, because it has kerning with many letters. */
static look_t look_at(const lv_font_t *font, uint32_t letter)
{
    look_t look = {0};
    lv_font_glyph_dsc_t glyph;
    emp_glyph_image_t image = {0};
    if (!lv_font_get_glyph_dsc(font, &glyph, letter, 'V') || glyph.resolved_font != font) {
        return look;
    }
    look.width = glyph.adv_w;
    if (glyph.box_w == 0U || emp_text_glyph_image(font, glyph.gid.index, EMP_GLYPH_GRAYSCALE, &image) != EMP_OK) {
        return look;
    }
    look.image_width = image.width;
    look.image_height = image.height;
    look.left = image.left;
    look.top = image.top;
    look.sum = 2166136261U; /* FNV-1a */
    for (size_t i = 0; i < image.stride * image.height; i++) {
        look.sum = (look.sum ^ image.pixels[i]) * 16777619U;
    }
    return look;
}

static void check_equal(const lv_font_t *latin, const lv_font_t *full, uint32_t first, uint32_t last)
{
    int different = 0;
    for (uint32_t letter = first; letter <= last; letter++) {
        const look_t one = look_at(latin, letter);
        const look_t other = look_at(full, letter);
        const bool is_equal = one.width == other.width && one.image_width == other.image_width &&
                              one.image_height == other.image_height && one.left == other.left && one.top == other.top &&
                              one.sum == other.sum;
        different += is_equal ? 0 : 1;
    }
    emp_check(different == 0, "both files give the same characters");
}

int main(void)
{
    static const uint32_t weights[] = {100, 400, 600, 900};
    start_text_app(100, 100, 1.0f);
    emp_check(add_font_file("Full", "InterVariable.ttf", false) == EMP_OK, "the app adds full Inter");
    for (size_t i = 0; i < sizeof(weights) / sizeof(weights[0]); i++) {
        for (int32_t size = 14; size <= 50; size += 18) {
            const lv_font_t *latin = get_font("Inter", weights[i], size);
            const lv_font_t *full = get_font("Full", weights[i], size);
            emp_check(latin->line_height == full->line_height && latin->base_line == full->base_line, "the line heights");
            check_equal(latin, full, 0x20, 0x24F);
            check_equal(latin, full, 0x1E00, 0x1EFF); /* for example Vietnamese */
            check_equal(latin, full, 0x2010, 0x2027); /* punctuation */
            check_equal(latin, full, 0x2070, 0x209C); /* raised and lowered digits */
            check_equal(latin, full, 0x20A0, 0x20BF); /* currencies */
            check_equal(latin, full, 0x2190, 0x2199); /* arrows */
            check_equal(latin, full, 0x2304, 0x2304); /* the arrow of a select */
            check_equal(latin, full, 0x2713, 0x2713); /* the mark of a checkbox */
        }
    }

    /* U+042F, a Cyrillic letter. It also proves that this program does not contain full Inter. */
    const look_t missing = look_at(get_font("Inter", 400, 50), 0x10FFFD);
    const look_t cyrillic = look_at(get_font("Inter", 400, 50), 0x42F);
    emp_check(missing.width > 0 && cyrillic.width == missing.width && cyrillic.sum == missing.sum,
              "a Cyrillic letter is missing");
    emp_check(look_at(get_font("Full", 400, 50), 0x42F).sum != missing.sum, "full Inter has the Cyrillic letter");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
