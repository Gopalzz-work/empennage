/* emp_text_shape puts the glyphs at the positions that LVGL uses. */

#include "text_test.h"

#include <emp_internal/text.h>

#include <string.h>

enum { CAPACITY = 32 };

#define MIDDLE "\xE4\xB8\xAD"      /* U+4E2D. Only symbols.otf has it. */
#define UNKNOWN "\xF0\x9F\x9A\x81" /* U+1F681. No font has it. */

static size_t shape(const lv_font_t *font, const char *text, emp_placed_glyph_t *glyphs)
{
    size_t count = 0;
    emp_check(emp_text_shape(font, text, strlen(text), glyphs, CAPACITY, &count) == EMP_OK, "the text has glyphs");
    return count;
}

static void check_positions(const lv_font_t *font)
{
    static const char text[] = "AVATAR To, Wave 0179";
    emp_placed_glyph_t glyphs[CAPACITY];
    const size_t count = shape(font, text, glyphs);
    emp_check(count == sizeof(text) - 1U, "each character has one glyph");
    for (size_t i = 0; i < count; i++) {
        /* LVGL measures the text to the next character, thus the kerning is included. */
        lv_font_glyph_dsc_t glyph;
        (void)lv_font_get_glyph_dsc(font, &glyph, (uint32_t)text[i], (uint32_t)text[i + 1U]);
        const float end = i + 1U < count ? glyphs[i + 1U].x : (float)measure(text, font);
        emp_check(end - glyphs[i].x == (float)glyph.adv_w, "the distance is the width that LVGL uses");
        emp_check(glyphs[i].y == 0.0f && glyphs[i].text_offset == i, "the line and the character of the glyph");
        emp_check(glyphs[i].glyph == glyph.gid.index && glyphs[i].font == glyph.resolved_font, "the glyph of LVGL");
    }
}

static void check_fallback(const lv_font_t *font)
{
    emp_placed_glyph_t glyphs[CAPACITY];
    const size_t count = shape(font, "a" MIDDLE UNKNOWN LV_SYMBOL_OK "b", glyphs);
    emp_check(count == 5U, "five characters");
    static const uint32_t offsets[] = {0, 1, 4, 8, 11};
    emp_glyph_image_t image = {0};
    for (size_t i = 0; i < count && i < 5U; i++) {
        emp_check(glyphs[i].text_offset == offsets[i], "the offset counts bytes");
        emp_check(glyphs[i].font != NULL, "a font of emp_text_font always gives a glyph");
        if (i != 3U) { /* The symbol comes from the font of LVGL. */
            emp_check(emp_text_glyph_image(glyphs[i].font, glyphs[i].glyph, EMP_GLYPH_GRAYSCALE, &image) == EMP_OK &&
                          image.width > 0U && image.height > 0U, "the glyph is visible, also the replacement");
        }
    }
    emp_check(glyphs[3].font == lv_font_get_default(), "LVGL supplies its symbols");

    /* A font that does not come from emp_text_font */
    emp_check(shape(lv_font_get_default(), "a" UNKNOWN, glyphs) == 2U, "a font of LVGL is permitted");
    emp_check(glyphs[0].font == lv_font_get_default() && glyphs[1].font == NULL, "no font has the character");
}

static void check_special_text(const lv_font_t *font)
{
    emp_placed_glyph_t glyphs[CAPACITY];
    size_t count = 0;
    emp_check(emp_text_shape(font, "abcd", 4, glyphs, 2, &count) == EMP_ERROR_LIMIT_REACHED && count == 4U,
              "more glyphs than the capacity");
    emp_check(glyphs[1].text_offset == 1U, "the glyphs below the capacity are correct");
    emp_check(emp_text_shape(font, NULL, 0, NULL, 0, &count) == EMP_OK && count == 0U, "an empty text");
    emp_check(emp_text_shape(NULL, "a", 1, glyphs, 2, &count) == EMP_ERROR_INVALID_ARGUMENT, "no font");

    /* The text ends in the middle of a character. The length is the limit, not the terminator. */
    emp_check(emp_text_shape(font, "a" MIDDLE, 2, glyphs, CAPACITY, &count) == EMP_OK && count == 2U,
              "a character that is not complete");
    static const char *const texts[] = {"a\xFF" "b", "a\x80" "b", "a\xE4" "b", "a\n\tb", "a\xE2\x80\x8B" "b"};
    for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
        count = shape(font, texts[i], glyphs);
        emp_check(count >= 3U && glyphs[count - 1U].x == (float)measure("a", font),
                  "wrong bytes and control characters have no width");
    }
}

int main(void)
{
    start_text_app(100, 100, 1.0f);
    emp_check(add_font_file("Symbols", "symbols.otf", true) == EMP_OK, "the app adds a fallback font");
    check_positions(get_font("Inter", 400, 16));
    check_positions(get_font("Inter", 700, 60));
    check_positions(lv_font_get_default());
    check_fallback(get_font("Inter", 400, 24));
    check_special_text(get_font("Inter", 400, 24));
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
