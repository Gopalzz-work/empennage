/* An app adds its own font files. */

#include "text_test.h"

#include <emp_internal/text.h>
#include <empennage/font.h>
#include <empennage/limits.h>
#include <empennage/log.h>

#include <stdlib.h>
#include <string.h>

static int unknown_family_warnings;

static void count_warnings(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING && strstr(message, "family name Unknown") != NULL) {
        unknown_family_warnings++;
    }
}

static void check_wrong_descriptions(void)
{
    static const char data[4] = {0};
    emp_check(emp_font_add(NULL) == EMP_ERROR_INVALID_ARGUMENT, "no description");
    emp_check(emp_font_add(&(emp_font_desc_t){.path = "x.ttf"}) == EMP_ERROR_INVALID_ARGUMENT, "no family");
    emp_check(emp_font_add(&(emp_font_desc_t){.family = "", .path = "x.ttf"}) == EMP_ERROR_INVALID_ARGUMENT,
              "an empty family");
    emp_check(emp_font_add(&(emp_font_desc_t){.family = "Blocks"}) == EMP_ERROR_INVALID_ARGUMENT, "no path or data");
    char family[EMP_FONT_FAMILY_MAX + 1];
    (void)memset(family, 'a', sizeof(family));
    family[EMP_FONT_FAMILY_MAX] = '\0';
    emp_check(emp_font_add(&(emp_font_desc_t){.family = family, .data = data, .size = sizeof(data)}) ==
                  EMP_ERROR_INVALID_ARGUMENT, "a family name without space for the terminator");
    emp_check(add_font_file("Blocks", "does-not-exist.ttf", false) == EMP_ERROR_FILE, "a missing file");
    emp_check(add_font_file("Blocks", "", false) == EMP_ERROR_FILE, "a folder");
}

/* The letter A is 80 pixels wide in blocks-regular.ttf and 100 pixels in blocks-bold.ttf. */
static void check_weights(void)
{
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds a font");
    emp_check(measure("A", get_font("Blocks", 900, 100)) == 80, "the only file supplies all weights");
    emp_check(add_font_file("Blocks", "blocks-bold.ttf", false) == EMP_OK, "the app adds a second weight");
    for (uint32_t weight = 100; weight <= 900; weight += 100) {
        const int32_t expected = weight <= 500U ? 80 : 100; /* as in CSS */
        emp_check(measure("A", get_font("Blocks", weight, 100)) == expected, "the closest weight supplies the text");
    }
}

static void check_sources(void)
{
    emp_check(add_font_file("Path", "Schrift \xC3\xA4 \xE5\xAD\x97.ttf", false) == EMP_OK, "a path with UTF-8");
    emp_check(measure("A", get_font("Path", 400, 100)) == 80, "the font of the path is usable");

    size_t size = 0;
    uint8_t *data = read_file(font_path("blocks-bold.ttf"), &size);
    emp_check(emp_font_add(&(emp_font_desc_t){.family = "Data", .data = data, .size = size}) == EMP_OK,
              "a font from memory");
    emp_check(measure("A", get_font("Data", 400, 100)) == 100, "the font from memory is usable");

    emp_check(measure("Text", get_font("Unknown", 400, 100)) == measure("Text", get_font("Inter", 400, 100)),
              "an unknown family uses Inter");
    (void)get_font("Unknown", 700, 20);
    emp_check(unknown_family_warnings == 1, "the log has one warning for the unknown family");

    (void)add_label("AB AB", get_font("Blocks", 400, 30), 4, 0);
    (void)add_label("A A", get_font("Blocks", 700, 30), 4, 36);
    (void)add_label("A A", get_font("Data", 400, 30), 100, 36);
    emp_check_image("own_font");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    free(data); /* The app can release it only after emp_stop. */
}

static void check_limit(void)
{
    start_text_app(180, 80, 1.0f);
    for (size_t i = 0; i < EMP_FONT_FILES_MAX; i++) {
        emp_check(add_font_file("Many", "blocks-regular.ttf", true) == EMP_OK, "a font below the limit");
    }
    emp_check(add_font_file("Many", "blocks-regular.ttf", true) == EMP_ERROR_LIMIT_REACHED, "a font above the limit");
    emp_check(measure("A", get_font("Many", 400, 100)) == 80, "the fonts below the limit are usable");
    emp_check(measure("A", get_font("Blocks", 400, 100)) != 80, "emp_stop removed the fonts of the first start");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_ERROR_NOT_STARTED, "before emp_start");
    emp_log_set(count_warnings, NULL);
    start_text_app(180, 80, 1.0f);
    check_wrong_descriptions();
    check_weights();
    check_sources();
    emp_log_set(NULL, NULL);
    check_limit();
    return emp_check_exit_code();
}
