/* The limit of 256 faces: a face is one font file with one weight. At the limit, a new weight gets a similar font, and a
 * fallback font uses its face with a similar weight. The text stays visible. */

#include "text_test.h"

#include <emp_internal/text.h>
#include <empennage/font.h>
#include <empennage/limits.h>
#include <empennage/log.h>

#include <stdio.h>
#include <string.h>

#define UNKNOWN "\xF0\x9F\x9A\x81" /* U+1F681. No font has it, thus it opens all fallback fonts. */
#define E_ACUTE 0xE9U                /* The fallback fonts have it, and the family Blocks does not. */

static int limit_warnings;

static void count_warnings(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING && strstr(message, "256") != NULL) {
        limit_warnings++;
    }
}

/* Returns the number that LVGL has for the glyph. It contains the font file. */
static uint32_t get_glyph_number(const lv_font_t *font, uint32_t letter)
{
    lv_font_glyph_dsc_t glyph = {0};
    emp_check(lv_font_get_glyph_dsc(font, &glyph, letter, 0) && glyph.adv_w > 0U, "the character is visible");
    return glyph.gid.index;
}

int main(void)
{
    emp_log_set(count_warnings, NULL);
    start_text_app(200, 40, 1.0f);
    for (int i = 0; i < EMP_FONT_FILES_MAX - 1; i++) {
        char family[16];
        (void)snprintf(family, sizeof(family), "Font %d", i);
        const emp_font_desc_t desc = {.family = family, .path = TEST_FONT_DIR "/InterVariable.ttf", .fallback = true};
        emp_check(emp_font_add(&desc) == EMP_OK, "the app adds a variable font");
    }
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds a font with one weight");

    const lv_font_t *fonts[9] = {NULL};
    for (uint32_t i = 0; i < 9U; i++) {
        fonts[i] = get_font("Blocks", 100U + i * 100U, 20);
    }
    emp_check(emp_text_face_count() == 10U, "9 weights open the face of Blocks and 9 faces of Inter");
    emp_check(limit_warnings == 0, "the fallback fonts are not open, thus the limit is far away");

    /* All fallback fonts with all weights need more than 256 faces. */
    const uint32_t number = get_glyph_number(fonts[0], E_ACUTE);
    for (uint32_t i = 0; i < 9U; i++) {
        (void)measure(UNKNOWN, fonts[i]);
        emp_check(get_glyph_number(fonts[i], E_ACUTE) == number, "each weight uses the same fallback font");
    }
    emp_check(emp_text_face_count() == 256U, "the number of faces has a limit");
    const lv_font_t *similar = get_font("Inter", 450, 20);
    (void)get_glyph_number(similar, 'A');
    emp_check(limit_warnings == 1, "the log has one warning");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
