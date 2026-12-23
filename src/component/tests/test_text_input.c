/* The descriptor and the set and get functions of a text input: defaults, copies, UTF-8, limits, names and errors. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

static char last_warning[EMP_LOG_MESSAGE_MAX];
static char last_error[EMP_LOG_MESSAGE_MAX];

static void record(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING) {
        (void)snprintf(last_warning, sizeof(last_warning), "%s", message);
    } else if (level == EMP_LOG_ERROR) {
        (void)snprintf(last_error, sizeof(last_error), "%s", message);
    }
}

static lv_obj_t *add_input(const emp_text_input_desc_t *desc)
{
    lv_obj_t *input = emp_text_input_create(emp_test_screen(), desc);
    emp_check(input != NULL, "the app creates a text input");
    return input;
}

static bool has_text(const lv_obj_t *input, const char *text)
{
    return strcmp(emp_text_input_text(input), text) == 0;
}

static void check_defaults(void)
{
    lv_obj_t *input = add_input(NULL);
    emp_check(has_text(input, ""), "a text input without a descriptor is empty");
    emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_height(input) == 36 && lv_obj_get_width(input) == 320,
              "a text input is as wide as its parent and as high as a button");
    lv_obj_delete(input);

    char text[] = "Rome";
    char placeholder[] = "City";
    emp_style_t style = {.w = 20};
    input = add_input(&(emp_text_input_desc_t){.text = text, .placeholder = placeholder, .style = &style});
    (void)memset(text, 'x', sizeof(text) - 1U);
    (void)memset(placeholder, 'x', sizeof(placeholder) - 1U);
    style.w = 1;
    emp_check(emp_test_run(0) == EMP_OK && has_text(input, "Rome") && lv_obj_get_width(input) == 80 &&
                  strcmp(emp_accessibility_name(input), "City") == 0,
              "the text input copies the texts and the style");
    lv_obj_delete(input);
}

static void check_cleaning(void)
{
    static const struct {
        const char *text;
        const char *result;
        const char *description;
    } cases[] = {
        {"Gr\xC3\xBC\xC3\x9F Gott", "Gr\xC3\xBC\xC3\x9F Gott", "Latin text stays the same"},
        {"1 \xE2\x82\xAC \xF0\x9F\x99\x82", "1 \xE2\x82\xAC \xF0\x9F\x99\x82", "characters of 3 and 4 bytes stay the same"},
        {"a\xFF" "b\xC3", "ab", "a wrong byte and a cut character are removed"},
        {"a\xC0\xAF" "b\xED\xA0\x80" "c", "abc", "a long form and a surrogate are removed"},
        {"a\x01" "b\x7F\xC2\x85", "ab", "control characters are removed"},
        {"a\tb", "a b", "a tab is a space"},
        {"a\r\nb\nc\rd", "a b c d", "each line end is one space"},
        {"a\n\nb", "a  b", "two line ends are two spaces"},
        {"a \r\n\n", "a ", "line ends at the end are removed"},
        {"\n", "", "a text of line ends is empty"},
    };
    lv_obj_t *input = add_input(NULL);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        emp_check(emp_text_input_set_text(input, cases[i].text) == EMP_OK && has_text(input, cases[i].result),
                  cases[i].description);
        lv_obj_t *second = add_input(&(emp_text_input_desc_t){.text = cases[i].text});
        emp_check(has_text(second, cases[i].result), "the descriptor has the same rules");
        lv_obj_delete(second);
    }
    lv_obj_delete(input);
}

static void check_set_text(void)
{
    lv_obj_t *input = add_input(&(emp_text_input_desc_t){.text = "one\ttwo"});
    emp_check(emp_text_input_set_text(input, emp_text_input_text(input)) == EMP_OK && has_text(input, "one two"),
              "the new text can be the old one");
    emp_check(emp_text_input_set_text(input, emp_text_input_text(input) + 1) == EMP_OK && has_text(input, "ne two"),
              "the new text can be a part of the old one");
    emp_check(emp_text_input_set_text(input, NULL) == EMP_OK && has_text(input, ""), "NULL is an empty text");

    char large[5000];
    (void)memset(large, 'm', sizeof(large) - 1U);
    large[sizeof(large) - 1U] = '\0';
    emp_check(emp_text_input_set_text(input, large) == EMP_OK && has_text(input, large) && emp_test_run(0) == EMP_OK,
              "the text can be long");
    lv_obj_clean(input);
    emp_check(emp_text_input_set_text(input, "x") == EMP_OK && emp_test_click(input) == EMP_OK &&
                  emp_test_text("y") == EMP_OK && emp_test_run(1000) == EMP_OK && has_text(input, "xy"),
              "an app that deletes the children causes no crash");
    lv_obj_delete(input);
}

/* The limit counts characters after the cleaning. */
static void check_limit(void)
{
    lv_obj_t *input = add_input(&(emp_text_input_desc_t){.text = "\xC3\xA4\xFF\xC3\xB6\xC3\xBC\n", .max_length = 3});
    emp_check(has_text(input, "\xC3\xA4\xC3\xB6\xC3\xBC"), "the limit counts characters and no invalid bytes");
    last_error[0] = '\0';
    emp_check(emp_text_input_set_text(input, "abcd") == EMP_ERROR_LIMIT_REACHED &&
                  has_text(input, "\xC3\xA4\xC3\xB6\xC3\xBC") && strstr(last_error, "max_length") != NULL,
              "a text that is too long is an error, and the old text stays");
    emp_check(emp_text_input_set_text(input, "a\xFF" "bc\x01\n") == EMP_OK && has_text(input, "abc"),
              "a text that fits after the cleaning is no error");
    lv_obj_delete(input);

    const uint32_t child_count = lv_obj_get_child_count(emp_test_screen());
    emp_check(emp_text_input_create(emp_test_screen(), &(emp_text_input_desc_t){.text = "abcd", .max_length = 3}) ==
                      NULL &&
                  emp_last_error() == EMP_ERROR_LIMIT_REACHED &&
                  lv_obj_get_child_count(emp_test_screen()) == child_count,
              "a first text that is too long is an error");
}

static void check_errors(void)
{
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    lv_obj_t *screen = emp_test_screen();
    emp_check(emp_text_input_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a text input needs a parent");
    emp_check(emp_text_input_create(screen, &(emp_text_input_desc_t){.size = (emp_size_t)3}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT && strstr(last_error, "size") != NULL,
              "a wrong size is an error, and the log names the field");
    emp_check(emp_text_input_create(screen, &(emp_text_input_desc_t){.text = "a", .style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT && lv_obj_get_child_count(screen) == 0U,
              "a wrong style is an error, and there is no new widget");

    lv_obj_t *plain = lv_textarea_create(screen);
    emp_check(emp_text_input_set_text(plain, "x") == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_text_input_set_error(NULL, true) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_text_input_text(plain)[0] == '\0',
              "a different widget is an error");
    lv_obj_delete(plain);
}

static void check_names(void)
{
    last_warning[0] = '\0';
    lv_obj_t *input = add_input(&(emp_text_input_desc_t){.text = "Rome", .placeholder = "City"});
    emp_check(last_warning[0] == '\0' && emp_accessibility_role(input) == EMP_ROLE_TEXT_INPUT &&
                  strcmp(emp_accessibility_name(input), "City") == 0,
              "without a name of the app, the name is the placeholder");
    emp_check(emp_text_input_set_text(input, "Oslo") == EMP_OK && emp_test_click(input) == EMP_OK &&
                  emp_test_text("!") == EMP_OK && has_text(input, "Oslo!") &&
                  strcmp(emp_accessibility_name(input), "City") == 0,
              "the name does not follow the content");
    lv_obj_delete(input);

    input = add_input(&(emp_text_input_desc_t){.placeholder = "City", .accessible_name = "Destination"});
    emp_check(strcmp(emp_accessibility_name(input), "Destination") == 0, "the name of the app is stronger");
    lv_obj_delete(input);
    emp_check(last_warning[0] == '\0', "a text input with a name is no warning");
    input = add_input(&(emp_text_input_desc_t){.text = "Rome"});
    emp_check(strstr(last_warning, "accessible_name") != NULL && emp_accessibility_name(input)[0] == '\0',
              "a text input without a name and a placeholder is a warning");
    lv_obj_delete(input);
}

/* The color has its final value after the transition. */
static bool has_border(const lv_obj_t *input, emp_color_t color)
{
    lv_color32_t value = {0};
    emp_check(emp_test_run(1000) == EMP_OK && emp_color_resolve(color, &value) == EMP_OK, "the color has a value");
    const lv_color_t border = lv_obj_get_style_border_color(input, LV_PART_MAIN);
    return border.red == value.red && border.green == value.green && border.blue == value.blue;
}

static void check_error_state(void)
{
    static const emp_style_t blue = {.border_color = EMP_BLUE_500};
    lv_obj_t *input = add_input(&(emp_text_input_desc_t){.style = &blue, .error = true, .accessible_name = "City"});
    emp_check(has_border(input, (emp_color_t)EMP_DANGER), "the error is stronger than the style of the app");
    emp_check(emp_text_input_set_error(input, false) == EMP_OK &&
                  has_border(input, (emp_color_t)EMP_BLUE_500),
              "the app can remove the error");
    emp_check(emp_text_input_set_error(input, false) == EMP_OK && emp_text_input_set_error(input, true) == EMP_OK &&
                  emp_text_input_set_error(input, true) == EMP_OK &&
                  has_border(input, (emp_color_t)EMP_DANGER),
              "the app can set each value two times");
    lv_obj_delete(input);
}

static void check_sizes(void)
{
    static const int32_t heights[] = {[EMP_SIZE_MD] = 36, [EMP_SIZE_SM] = 32, [EMP_SIZE_LG] = 44};
    for (int size = 0; size < 3; size++) {
        lv_obj_t *input = add_input(&(emp_text_input_desc_t){.placeholder = "City", .size = (emp_size_t)size});
        lv_obj_update_layout(input);
        emp_check(lv_obj_get_height(input) == heights[size], "each size has the height of the button");
        lv_obj_delete(input);
    }
}

int main(void)
{
    emp_check(emp_text_input_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_NOT_STARTED,
              "a text input needs a running app");
    emp_log_set(record, NULL);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_defaults();
    check_cleaning();
    check_set_text();
    check_limit();
    check_errors();
    check_names();
    check_error_state();
    check_sizes();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
