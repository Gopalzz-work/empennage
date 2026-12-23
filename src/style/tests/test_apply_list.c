/* A list of styles gives the same result as one call for each style, but the widget changes only one time. */

#include <emp_internal/style.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

enum { STATE_COUNT = 16, LIST_MAX = EMP_STYLES_MAX + 2 };

static const emp_style_t ring = {.name = "ring", .focus = {.outline = 2, .outline_color = EMP_RED_500}};
static const emp_style_t base = {
    .name = "base", .flow = EMP_ROW, .gap = 2, .pad = 4, .radius = EMP_RADIUS_MD, .weight = EMP_WEIGHT_MEDIUM,
    .transition = EMP_TRANSITION_COLORS,
};
static const emp_style_t look = {
    .name = "look", .bg = EMP_BLUE_500, .shadow = EMP_SHADOW_MD,
    .hover = {.bg = EMP_BLUE_600}, .pressed = {.bg = EMP_BLUE_700, .pad = 5}, .disabled = {.opacity = 50},
};
static const emp_style_t size = {.name = "size", .h = 9, .pad_x = 3, .text_size = EMP_TEXT_4XL};
static const emp_style_t wrong = {.name = "wrong", .opacity = 200};

static lv_obj_t *add_widget(lv_obj_t *parent)
{
    lv_obj_t *widget = lv_obj_create(parent);
    lv_obj_remove_style_all(widget);
    return widget;
}

/* Returns true if all values of LVGL are equal in all states. */
static bool look_equal(const lv_obj_t *first, const lv_obj_t *second)
{
    static const lv_state_t states[] = {LV_STATE_HOVERED, LV_STATE_FOCUS_KEY, LV_STATE_PRESSED, LV_STATE_DISABLED};
    bool equal = true;
    for (unsigned int combination = 0; combination < STATE_COUNT; combination++) {
        unsigned int selector = LV_PART_MAIN;
        for (unsigned int i = 0; i < sizeof(states) / sizeof(states[0]); i++) {
            selector |= (combination & (1U << i)) != 0U ? (unsigned int)states[i] : 0U;
        }
        for (unsigned int i = LV_STYLE_PROP_INV + 1U; i < LV_STYLE_NUM_BUILT_IN_PROPS; i++) {
            /* lv_obj_get_style_prop also accepts states in its part. */
            const lv_style_value_t a = lv_obj_get_style_prop(first, (lv_part_t)selector, (lv_style_prop_t)i);
            const lv_style_value_t b = lv_obj_get_style_prop(second, (lv_part_t)selector, (lv_style_prop_t)i);
            equal = equal && a.ptr == b.ptr;
        }
    }
    return equal;
}

static emp_result_t apply_each(lv_obj_t *widget, const emp_style_t *const *styles, size_t count)
{
    emp_result_t result = EMP_OK;
    for (size_t i = 0; i < count && result == EMP_OK; i++) {
        result = emp_style_apply(widget, styles[i]);
    }
    return result;
}

static int32_t pad_top(const lv_obj_t *widget)
{
    return lv_obj_get_style_pad_top(widget, LV_PART_MAIN);
}

/* --- The same result --- */

/* Applies the list to one widget and each style to another one. Both widgets have the style first, if it is not NULL. */
static void compare(const emp_style_t *first, const emp_style_t *const *styles, size_t count, const char *description)
{
    lv_obj_t *widgets[] = {add_widget(emp_test_screen()), add_widget(emp_test_screen())};
    for (size_t i = 0; i < 2 && first != NULL; i++) {
        emp_check(emp_style_apply(widgets[i], first) == EMP_OK, "the widget accepts the first style");
    }
    const bool accepted = emp_style_apply_list(widgets[0], styles, count) == EMP_OK &&
                          apply_each(widgets[1], styles, count) == EMP_OK;
    emp_check(accepted && look_equal(widgets[0], widgets[1]), description);
}

static void check_equal_result(void)
{
    static const emp_style_t *const styles[] = {&ring, &base, &look, &size};
    static const emp_style_t *const twice[] = {&size, &look, &base, &size, &look};
    compare(NULL, styles, 4, "a list gives the values of separate calls");
    compare(&size, styles, 4, "a style that the widget already has moves to its place in the list");
    compare(&base, styles, 0, "a list without styles changes nothing");
    compare(NULL, twice, 5, "a style that is in the list two times has its last place");

    lv_obj_t *widget = add_widget(emp_test_screen());
    emp_check(emp_style_apply_list(widget, styles, 4) == EMP_OK && pad_top(widget) == 16, "the list has a padding");
    emp_check(emp_style_remove(widget, &size) == EMP_OK && emp_style_remove(widget, &ring) == EMP_OK &&
                  emp_style_remove(widget, &look) == EMP_OK && emp_style_remove(widget, &base) == EMP_OK,
              "the app can remove each style of a list");
}

static void check_children(void)
{
    static const emp_style_t *const styles[] = {&base, &size};
    static const emp_style_t bold = {.weight = EMP_WEIGHT_BOLD};
    lv_obj_t *parent = add_widget(emp_test_screen());
    lv_obj_t *child = add_widget(parent);
    emp_check(emp_style_apply(child, &bold) == EMP_OK && emp_style_apply_list(parent, styles, 2) == EMP_OK,
              "a parent and its child have styles");
    const int32_t line_height = lv_font_get_line_height(lv_obj_get_style_text_font(child, LV_PART_MAIN)) +
                                lv_obj_get_style_text_line_space(child, LV_PART_MAIN);
    emp_check(line_height == 40, "the children follow the text size of the list");
}

/* --- One change --- */

static void count_event(lv_event_t *event)
{
    unsigned int *count = lv_event_get_user_data(event);
    (*count)++;
}

static unsigned int count_changes(bool as_list)
{
    static const emp_style_t *const styles[] = {&ring, &base, &look, &size};
    unsigned int count = 0;
    lv_obj_t *widget = add_widget(emp_test_screen());
    emp_check(lv_obj_add_event_cb(widget, count_event, LV_EVENT_STYLE_CHANGED, &count) != NULL, "the test sees changes");
    const emp_result_t result = as_list ? emp_style_apply_list(widget, styles, 4) : apply_each(widget, styles, 4);
    emp_check(result == EMP_OK, "the widget accepts the styles");
    const unsigned int changes = count;
    lv_obj_delete(widget);
    emp_check(count == changes, "a deleted widget calculates no new styles");
    return changes;
}

static void check_first_styles(void)
{
    static const emp_style_t *const styles[] = {&base, &look};
    lv_obj_t *widget = add_widget(emp_test_screen());
    emp_check(emp_style_apply_list(widget, styles, 2) == EMP_OK, "the widget accepts a list");
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    const uint32_t color = lv_color_to_u32(lv_obj_get_style_bg_color(widget, LV_PART_MAIN)) & 0xFFFFFFU;
    emp_check(color == 0x155DFC, "the first styles and states of a widget start no transition");
}

/* --- Errors --- */

static void check_error(const emp_style_t *const *styles, size_t count, emp_result_t expected, const char *description)
{
    lv_obj_t *widgets[] = {add_widget(emp_test_screen()), add_widget(emp_test_screen())};
    emp_check(emp_style_apply(widgets[0], &base) == EMP_OK && emp_style_apply(widgets[1], &base) == EMP_OK,
              "the widget accepts a style");
    emp_check(apply_each(widgets[1], styles, count) == expected, "separate calls have this error");
    emp_check(emp_style_apply_list(widgets[0], styles, count) == expected && pad_top(widgets[0]) == 16, description);
}

static void check_errors(void)
{
    static const emp_style_t small = {.pad = 1};
    static const emp_style_t *const with_null[] = {&small, NULL, &wrong};
    static const emp_style_t *const with_wrong[] = {&small, &wrong, NULL};
    check_error(with_null, 3, EMP_ERROR_INVALID_ARGUMENT, "NULL in a list is an error, and the widget does not change");
    check_error(with_wrong, 3, EMP_ERROR_INVALID_ARGUMENT, "a wrong value is an error, and the widget does not change");

    emp_style_t many[LIST_MAX] = {0};
    const emp_style_t *styles[LIST_MAX];
    for (size_t i = 0; i < LIST_MAX; i++) {
        many[i].pad = (float)(i + 1U);
        styles[i] = &many[i];
    }
    check_error(styles, EMP_STYLES_MAX, EMP_ERROR_LIMIT_REACHED,
                "the styles of the widget count for the limit, and the widget does not change");
    lv_obj_t *widget = add_widget(emp_test_screen());
    emp_check(emp_style_apply_list(widget, styles, EMP_STYLES_MAX) == EMP_OK && pad_top(widget) == 64,
              "a list can have 16 styles");
    emp_check(emp_style_apply_list(widget, styles, 3) == EMP_OK && pad_top(widget) == 12,
              "a full widget accepts a list of its own styles");
    emp_check(emp_style_apply_list(NULL, styles, 1) == EMP_ERROR_INVALID_ARGUMENT, "a list needs a widget");
    emp_check(emp_style_apply_list(widget, NULL, 0) == EMP_OK, "an empty list needs no memory");
}

int main(void)
{
    static const emp_style_t *const styles[] = {&base};
    emp_check(emp_style_apply_list(NULL, styles, 1) == EMP_ERROR_NOT_STARTED, "a list needs a running app");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_equal_result();
    check_children();
    emp_check(count_changes(true) == 1U, "a list changes the widget one time");
    emp_check(count_changes(false) > 1U, "separate calls change the widget more than one time");
    check_first_styles();
    check_errors();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
