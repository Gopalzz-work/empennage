/* The limit of 1024 fonts. An app that moves between monitors with many display scales must not lose its text. */

#include "text_test.h"

#include <emp_internal/text.h>
#include <empennage/log.h>

#include <string.h>

static int limit_warnings;

static void count_warnings(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING && strstr(message, "more than 1024 fonts") != NULL) {
        limit_warnings++;
    }
}

static void check_arguments(void)
{
    const lv_font_t *font = NULL;
    emp_check(emp_text_font("Inter", 99, 16, &font) == EMP_ERROR_INVALID_ARGUMENT, "a weight below 100");
    emp_check(emp_text_font("Inter", 901, 16, &font) == EMP_ERROR_INVALID_ARGUMENT, "a weight above 900");
    emp_check(emp_text_font("Inter", 400, 0, &font) == EMP_ERROR_INVALID_ARGUMENT, "the size 0");
    emp_check(emp_text_font("Inter", 400, 1025, &font) == EMP_ERROR_INVALID_ARGUMENT, "a size above 1024");
    emp_check(emp_text_font(NULL, 400, 16, &font) == EMP_ERROR_INVALID_ARGUMENT && font == NULL, "no family");
}

int main(void)
{
    emp_log_set(count_warnings, NULL);
    start_text_app(200, 40, 1.0f);
    check_arguments();
    for (int32_t size = 1; size <= 512; size++) {
        (void)get_font("Inter", 400, size);
        (void)get_font("Inter", 700, size);
    }
    emp_check(limit_warnings == 0, "1024 fonts are permitted");

    const lv_font_t *similar = get_font("Inter", 600, 20);
    emp_check(similar == get_font("Inter", 700, 20), "a font above the limit is the most similar font");
    emp_check(get_font("Inter", 400, 600) == get_font("Inter", 400, 512), "the closest size replaces a size");
    emp_check(get_font("Unknown", 400, 20) == get_font("Inter", 400, 20), "the family has the lowest priority");
    emp_check(limit_warnings == 1, "the log has one warning");
    (void)add_label("Text is visible", similar, 4, 4);
    emp_check_image("many_fonts");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
