/* A library without a font, as with the CMake option EMP_FONT=none. */

#include "text_test.h"

#include <empennage/button.h>
#include <empennage/limits.h>
#include <empennage/log.h>

#include <string.h>

static int missing_font_errors;
static int other_messages;

static void count_messages(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_ERROR && strstr(message, "EMP_FONT") != NULL && strstr(message, "emp_font_add") != NULL) {
        missing_font_errors++;
    } else if (level >= EMP_LOG_WARNING) {
        other_messages++;
    }
}

static void start(void)
{
    missing_font_errors = 0;
    other_messages = 0;
    start_text_app(200, 100, 1.0f);
    emp_check(missing_font_errors == 0, "the start gives no error, because the app can add a font after it");
}

static void stop(void)
{
    emp_check(other_messages == 0, "the log has no other warning or error");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

/* The app forgot its font. The text is visible with the small font of LVGL, and the log has the reason. */
static void check_without_font(void)
{
    start();
    lv_obj_t *label = add_label("AB", get_font("Inter", 400, 100), 0, 0);
    emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_width(label) > 0 && lv_obj_get_height(label) > 0,
              "the font of LVGL shows the text");
    emp_check(missing_font_errors == 1, "the log has one error that names the option and the function");
    (void)add_label("AB", get_font("Brand", 700, 20), 0, 50);
    emp_check(emp_test_run(0) == EMP_OK && missing_font_errors == 1, "more text gives no more errors");

    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds a font later");
    emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_width(label) == 80 + 80 - 20,
              "the label uses the new font with its kerning");
    stop();
}

/* The default theme uses the family Inter. The first font of the app replaces it. */
static void check_own_font(void)
{
    start();
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds a font");
    emp_check(add_font_file("Bold", "blocks-bold.ttf", false) == EMP_OK, "the app adds a second font");
    emp_check(measure("A", get_font("Blocks", 400, 100)) == 80, "the family of the app");
    emp_check(measure("A", get_font("Bold", 400, 100)) == 100, "the second family of the app");
    emp_check(measure("A", get_font("Inter", 400, 100)) == 80, "the first font replaces Inter");
    emp_check(add_font_file("Blocks", "blocks-bold.ttf", false) == EMP_OK, "the app adds a second weight");
    emp_check(measure("A", get_font("Inter", 700, 100)) == 100, "the family of the first font supplies the weights");
    emp_check(emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "AB"}) != NULL, "a component has text");
    (void)add_label("AB " LV_SYMBOL_OK " \xE4\xB8\xAD", get_font("Inter", 400, 30), 0, 50); /* No font has U+4E2D. */
    emp_check(emp_test_run(0) == EMP_OK, "the text is drawn");
    emp_check(missing_font_errors == 0, "an app with a font gets no error");
    stop();
}

static void check_limit(void)
{
    start();
    for (size_t i = 0; i < EMP_FONT_FILES_MAX; i++) {
        emp_check(add_font_file("Many", "blocks-regular.ttf", true) == EMP_OK, "a font below the limit");
    }
    emp_check(measure("A", get_font("Many", 400, 100)) == 80, "the fonts are usable");
    emp_check(add_font_file("Many", "blocks-regular.ttf", true) == EMP_ERROR_LIMIT_REACHED, "the limit is the same");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    emp_log_set(count_messages, NULL);
    check_without_font();
    check_own_font();
    check_limit();
    return emp_check_exit_code();
}
