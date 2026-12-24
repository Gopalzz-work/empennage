/* The limit of 256 faces: a face is one font file with one weight. At the limit, a new weight gets a similar font, and the text
 * stays visible. */

#include "text_test.h"

#include <emp_internal/text.h>
#include <empennage/font.h>
#include <empennage/limits.h>
#include <empennage/log.h>

#include <stdio.h>
#include <string.h>

static int limit_warnings;

static void count_warnings(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING && strstr(message, "256") != NULL) {
        limit_warnings++;
    }
}

int main(void)
{
    emp_log_set(count_warnings, NULL);
    start_text_app(200, 40, 1.0f);
    for (int i = 0; i < EMP_FONT_FILES_MAX; i++) {
        char family[16];
        (void)snprintf(family, sizeof(family), "Font %d", i);
        const emp_font_desc_t desc = {.family = family, .path = TEST_FONT_DIR "/InterVariable.ttf", .fallback = true};
        emp_check(emp_font_add(&desc) == EMP_OK, "the app adds a variable font");
    }
    /* Each font of a new weight needs one face of each file. */
    const lv_font_t *last = NULL;
    for (uint32_t weight = 100; weight <= 900U; weight += 50U) {
        emp_check(emp_text_font("Inter", weight, 20, &last) == EMP_OK && last != NULL, "each weight has a font");
    }
    emp_check(limit_warnings == 1, "the log has one warning");
    lv_font_glyph_dsc_t glyph;
    emp_check(last != NULL && lv_font_get_glyph_dsc(last, &glyph, 'A', 0) && glyph.adv_w > 0U, "the text is visible");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
