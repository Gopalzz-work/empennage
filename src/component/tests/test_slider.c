/* The values of a slider: range, step, exact numbers, errors, style and size. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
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

/* The slider gets the focus, and thus the keys. */
static lv_obj_t *add_slider(const emp_slider_desc_t *desc)
{
    lv_obj_t *slider = emp_slider_create(emp_test_screen(), desc);
    emp_check(slider != NULL, "the app creates a slider");
    lv_group_focus_obj(slider);
    return slider;
}

/* The values must be equal in each bit, thus the test does not use a tolerance. */
static bool is_exact(double value, double expected)
{
    return memcmp(&value, &expected, sizeof(value)) == 0;
}

static bool has_value(const lv_obj_t *slider, double expected)
{
    return is_exact(emp_slider_value(slider), expected);
}

static double value_after(const lv_obj_t *slider, uint32_t key)
{
    emp_check(emp_test_key(key, 0) == EMP_OK, "the slider gets a key");
    return emp_slider_value(slider);
}

/* --- Create --- */

static void check_defaults(void)
{
    lv_obj_t *slider = add_slider(NULL);
    emp_check(has_value(slider, 0) && is_exact(value_after(slider, LV_KEY_END), 100) &&
                  is_exact(value_after(slider, LV_KEY_LEFT), 99),
              "a slider without a descriptor has the range 0 to 100 and the step 1");
    emp_check(strstr(last_warning, "slider") != NULL, "the log has a warning for a slider without a name");
    emp_check(emp_accessibility_role(slider) == EMP_ROLE_SLIDER, "the role is slider");
    lv_obj_delete(slider);

    last_warning[0] = '\0';
    slider = add_slider(&(emp_slider_desc_t){.min = 10, .max = 20, .accessible_name = "Volume"});
    emp_check(has_value(slider, 10), "the value 0 selects min if it is outside of the range");
    emp_check(strcmp(emp_accessibility_name(slider), "Volume") == 0 && last_warning[0] == '\0',
              "the slider has the name of the descriptor");
    lv_obj_delete(slider);

    slider = add_slider(&(emp_slider_desc_t){.min = -10, .max = 10, .accessible_name = "Balance"});
    emp_check(has_value(slider, 0), "the value 0 stays 0 inside of the range");
    lv_obj_delete(slider);
    slider = add_slider(&(emp_slider_desc_t){.max = 10, .step = 4, .value = 7, .accessible_name = "Volume"});
    emp_check(has_value(slider, 8), "the slider uses the nearest step");
    emp_check(is_exact(value_after(slider, LV_KEY_END), 8), "the last value is the last step inside of the range");
    lv_obj_delete(slider);
}

typedef struct wrong_desc {
    const char *name;
    emp_slider_desc_t desc;
} wrong_desc_t;

static void check_errors(void)
{
    const wrong_desc_t wrong[] = {
        {"max is below min", {.min = 2, .max = 1}},
        {"max is equal to min", {.min = 2, .max = 2}},
        {"the step is negative", {.max = 10, .step = -1}},
        {"the step is larger than the range", {.max = 10, .step = 10.5}},
        {"the default step is larger than the range", {.max = 0.5}},
        {"the value is above max", {.max = 10, .value = 10.5}},
        {"the value is below min", {.max = 10, .value = -1}},
        {"min is not a number", {.min = NAN, .max = 1}},
        {"max is not a number", {.max = NAN}},
        {"the step is not a number", {.max = 1, .step = NAN}},
        {"the value is not a number", {.max = 1, .value = NAN}},
        {"min is infinite", {.min = -INFINITY, .max = 1}},
        {"max is infinite", {.max = INFINITY}},
        {"the step is infinite", {.max = 1, .step = INFINITY}},
        {"the value is infinite", {.max = 1, .value = INFINITY}},
        {"the step is too small for the range", {.max = 1e300}},
        {"the step does not change a large value", {.min = 1e17, .max = 1e17 + 1000.0}},
        {"the size is unknown", {.size = (emp_size_t)99}},
    };
    for (size_t i = 0; i < sizeof(wrong) / sizeof(wrong[0]); i++) {
        last_error[0] = '\0';
        emp_check(emp_slider_create(emp_test_screen(), &wrong[i].desc) == NULL &&
                      emp_last_error() == EMP_ERROR_INVALID_ARGUMENT && strstr(last_error, "slider") != NULL,
                  wrong[i].name);
    }
    emp_check(emp_slider_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a slider needs a parent");
    emp_check(lv_obj_get_child_count(emp_test_screen()) == 0U, "an error leaves no widget");
}

/* --- Exact values --- */

/* The compiler reads each literal with the smallest possible error. A value of the slider must be the same number. */
static void check_tenths(void)
{
    static const double tenths[] = {0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1};
    lv_obj_t *slider = add_slider(&(emp_slider_desc_t){.max = 1, .step = 0.1, .accessible_name = "Opacity"});
    for (size_t i = 1; i < 11U; i++) {
        emp_check(is_exact(value_after(slider, LV_KEY_RIGHT), tenths[i]), "each step up is exact");
    }
    emp_check(is_exact(value_after(slider, LV_KEY_RIGHT), 1), "the value stops at max");
    for (size_t i = 10; i > 0U; i--) {
        emp_check(is_exact(value_after(slider, LV_KEY_LEFT), tenths[i - 1U]), "each step down is exact");
    }
    emp_check(is_exact(value_after(slider, LV_KEY_LEFT), 0), "the value stops at min");
    for (size_t i = 0; i < 11U; i++) {
        emp_check(emp_slider_set_value(slider, tenths[i]) == EMP_OK && has_value(slider, tenths[i]),
                  "the app reads the same number that it wrote");
    }
    lv_obj_delete(slider);

    slider = add_slider(&(emp_slider_desc_t){.min = -1, .max = 1, .step = 0.1, .accessible_name = "Balance"});
    for (int i = 0; i < 3; i++) {
        (void)value_after(slider, LV_KEY_LEFT);
    }
    emp_check(has_value(slider, -0.3), "a negative step is exact");
    for (int i = 0; i < 3; i++) {
        (void)value_after(slider, LV_KEY_RIGHT);
    }
    emp_check(has_value(slider, 0), "the way back gives 0 again");
    lv_obj_delete(slider);

    slider = add_slider(&(emp_slider_desc_t){.min = 0.2, .max = 0.3, .step = 0.1, .accessible_name = "Small"});
    emp_check(has_value(slider, 0.2) && is_exact(value_after(slider, LV_KEY_RIGHT), 0.3),
              "a range with one step accepts the step, also if max - min has a rounding error");
    lv_obj_delete(slider);
}

typedef struct range_case {
    const char *name;
    double min;
    double max;
    double step;
    double second; /* the value after one step */
} range_case_t;

static void check_ranges(void)
{
    static const range_case_t cases[] = {
        {"a third of the range", 0, 1, 1.0 / 3.0, 1.0 / 3.0},
        {"a very large range", 0, 1e300, 1e299, 1e299},
        {"the largest range", -DBL_MAX, DBL_MAX, DBL_MAX, 0},
        {"a very small range", 0, 1e-20, 1e-21, 1e-21},
        {"the smallest range", 0, 1e-300, 1e-301, 1e-301},
        {"large values with small steps", 1e12, 1e12 + 1.0, 0.25, 1e12 + 0.25},
        {"many steps", 0, 1e14, 1, 1},
        {"a range with an odd decimal end", 0, 3.14159, 0.01, 0.01},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        const range_case_t *range = &cases[i];
        lv_obj_t *slider = add_slider(&(emp_slider_desc_t){
            .min = range->min, .max = range->max, .step = range->step, .value = range->min, .accessible_name = "Range"});
        emp_check(has_value(slider, range->min) && is_exact(value_after(slider, LV_KEY_RIGHT), range->second),
                  range->name);
        const double last = value_after(slider, LV_KEY_END);
        emp_check(isfinite(last) && last <= range->max && range->max / range->step - last / range->step < 1.0,
                  "the last value is inside of the range and near max");
        emp_check(emp_test_click(slider) == EMP_OK && emp_slider_value(slider) > range->min &&
                      emp_slider_value(slider) < range->max,
                  "a click in the center selects a value inside of the range");
        emp_check(is_exact(value_after(slider, LV_KEY_HOME), range->min), "Home returns to min");
        lv_obj_delete(slider);
    }
    lv_obj_t *slider = add_slider(&(emp_slider_desc_t){.max = 1, .step = 1.0 / 3.0, .accessible_name = "Third"});
    emp_check(is_exact(value_after(slider, LV_KEY_END), 1), "three thirds are 1");
    lv_obj_delete(slider);
}

/* --- Set and get --- */

static void count_call(lv_obj_t *slider, double value, void *user_data)
{
    (void)slider;
    (void)value;
    unsigned int *calls = user_data;
    (*calls)++;
}

static void check_set(void)
{
    unsigned int calls = 0;
    lv_obj_t *slider = add_slider(&(emp_slider_desc_t){.max = 10,
                                                       .step = 2,
                                                       .value = 4,
                                                       .on_change = count_call,
                                                       .on_commit = count_call,
                                                       .accessible_name = "Volume",
                                                       .user_data = &calls});
    emp_check(emp_slider_set_value(slider, 6.5) == EMP_OK && has_value(slider, 6), "the set function uses the nearest step");
    const double wrong[] = {-0.5, 10.5, NAN, INFINITY, -INFINITY};
    for (size_t i = 0; i < sizeof(wrong) / sizeof(wrong[0]); i++) {
        emp_check(emp_slider_set_value(slider, wrong[i]) == EMP_ERROR_INVALID_ARGUMENT && has_value(slider, 6),
                  "a wrong value is an error and changes nothing");
    }
    emp_check(emp_test_run(20) == EMP_OK && calls == 0U, "the set function calls no callback");
    lv_obj_set_state(slider, LV_STATE_DISABLED, true);
    emp_check(emp_slider_set_value(slider, 0) == EMP_OK && has_value(slider, 0), "the app can set a disabled slider");
    lv_obj_delete(slider);

    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Button"});
    emp_check(emp_slider_set_value(button, 1) == EMP_ERROR_INVALID_ARGUMENT && is_exact(emp_slider_value(button), 0),
              "a button is not a slider");
    emp_check(emp_slider_set_value(NULL, 1) == EMP_ERROR_INVALID_ARGUMENT && is_exact(emp_slider_value(NULL), 0),
              "NULL is not a slider");
    lv_obj_delete(button);
}

/* --- Style and size --- */

static void check_style(void)
{
    static const emp_style_t wide = {.w = 60, .margin_t = 2};
    static const emp_size_t sizes[] = {EMP_SIZE_SM, EMP_SIZE_MD, EMP_SIZE_LG};
    int32_t last_knob = 0;
    for (size_t i = 0; i < 3U; i++) {
        lv_obj_t *slider = add_slider(&(emp_slider_desc_t){.size = sizes[i], .accessible_name = "Volume"});
        emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_width(slider) == 160 && lv_obj_get_height(slider) >= 24,
                  "each size is a sufficient target for a finger");
        const int32_t knob = lv_obj_get_style_width(slider, LV_PART_KNOB);
        emp_check(knob > last_knob, "a larger size has a larger knob");
        last_knob = knob;
        lv_obj_delete(slider);
    }
    lv_obj_t *slider = add_slider(&(emp_slider_desc_t){.style = &wide, .accessible_name = "Volume"});
    emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_width(slider) == 240, "the style of the app changes the width");
    lv_obj_delete(slider);

    static const emp_style_t wrong = {.pad = EMP_FULL};
    emp_check(emp_slider_create(emp_test_screen(), &(emp_slider_desc_t){.style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT &&
                  lv_obj_get_child_count(emp_test_screen()) == 0U,
              "a wrong style is an error and leaves no widget");
}

int main(void)
{
    emp_check(emp_slider_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_NOT_STARTED,
              "a slider needs a running app");
    emp_log_set(record, NULL);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_defaults();
    check_errors();
    check_tenths();
    check_ranges();
    check_set();
    check_style();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_slider_set_value(NULL, 1) == EMP_ERROR_NOT_STARTED, "a set function needs a running app");
    return emp_check_exit_code();
}
