/* Changes during a transition: a new direction, a new style, a new theme and the end of the widget. */

#include "transition_check.h"

#include <emp_internal/system.h>
#include <empennage/testkit.h>
#include <stddef.h>

static const emp_style_t fade = {
    .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 100, .ease = EMP_EASE_LINEAR,
    .hover = {.bg = EMP_RGB(0xC80000)},
};

static int32_t red(const lv_obj_t *widget)
{
    return (int32_t)(background(widget) >> 16U);
}

/* --- A new direction --- */

static void check_direction(void)
{
    lv_obj_t *widget = add_widget(&fade);
    point_at_widget(true);
    run(50);
    point_at_widget(false);
    emp_check(red(widget) == 100, "the value does not jump when the mouse leaves early");
    run(50);
    emp_check(red(widget) == 50, "the way back starts with the value of that moment");
    point_at_widget(true);
    emp_check(red(widget) == 50, "the value does not jump when the mouse comes back");
    run(100);
    emp_check(red(widget) == 200, "the change is complete after its full duration");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* The user moves the mouse at each possible time. No step is larger than the largest step of the curve. */
static void check_no_jump(void)
{
    static const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .w = 25, .h = 10, .transition = EMP_TRANSITION_ALL, .duration = 200,
        .hover = {.bg = EMP_RGB(0xC80000), .w = 35},
    };
    lv_obj_t *widget = add_widget(&style);
    use_style_size(widget);
    run(10);
    int32_t old_red = red(widget);
    int32_t old_width = lv_obj_get_width(widget);
    bool is_smooth = true;
    bool is_over_widget = false;
    for (int i = 0; i < 300; i++) {
        if (i % 7 == 0 || i % 11 == 0) {
            is_over_widget = !is_over_widget;
            point_at_widget(is_over_widget);
        }
        run(10);
        const int32_t red_step = LV_ABS(red(widget) - old_red);
        const int32_t width_step = LV_ABS(lv_obj_get_width(widget) - old_width);
        is_smooth = is_smooth && red_step <= 30 && width_step <= 7; /* 15 percent of the full change */
        old_red = red(widget);
        old_width = lv_obj_get_width(widget);
    }
    emp_check(is_smooth, "no value jumps, also with many changes of the direction");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* LVGL has more states than a style. The focus of a click must not start the change again. */
static void check_other_state(void)
{
    lv_obj_t *widget = add_widget(&fade);
    point_at_widget(true);
    run(50);
    lv_obj_add_state(widget, LV_STATE_FOCUSED);
    run(50);
    emp_check(red(widget) == 200, "a state without a block does not change the time");
    lv_obj_add_state(widget, LV_STATE_CHECKED);
    emp_check(red(widget) == 200, "a complete change stays complete");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* The change to the new block has no transition, thus the old transition must also end. */
static void check_block_without_transition(void)
{
    static const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .opacity = 100, .transition = EMP_TRANSITION_ALL, .duration = 100,
        .ease = EMP_EASE_LINEAR,
        .hover = {.bg = EMP_RGB(0xC80000), .opacity = 50, .transition = EMP_TRANSITION_NONE},
        .pressed = {.bg = EMP_RGB(0x640000), .transition = EMP_TRANSITION_OPACITY},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    emp_check(red(widget) == 200, "a block without a transition applies immediately");
    point_at_widget(false);
    run(50);
    emp_check(red(widget) == 100, "the base block has a transition");
    point_at_widget(true);
    emp_check(red(widget) == 200, "a block without a transition ends the transition that runs");
    check_idle();
    point_at_widget(false);
    run(50);
    lv_obj_add_state(widget, LV_STATE_PRESSED);
    emp_check(red(widget) == 100 && is_near(lv_obj_get_style_opa_layered(widget, LV_PART_MAIN), 191),
              "only the opacity has a transition now");
    run(100);
    emp_check(lv_obj_get_style_opa_layered(widget, LV_PART_MAIN) == 255, "the opacity is complete");
    lv_obj_clean(emp_test_screen());
}

/* --- The monitor --- */

/* Returns the number of different values in this time. */
static int count_steps(const lv_obj_t *widget, uint32_t milliseconds)
{
    int count = 0;
    for (uint32_t time = 0; time < milliseconds; time += 10U) {
        const int32_t old_value = red(widget);
        run(10);
        count += red(widget) != old_value ? 1 : 0;
    }
    return count;
}

/* The values follow the frames of the monitor, but the time of the transition stays the same. */
static void check_frame_period(void)
{
    static const emp_style_t style = {.bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 400,
                                      .ease = EMP_EASE_LINEAR, .hover = {.bg = EMP_RGB(0xC80000)}};
    lv_obj_t *widget = add_widget(&style);
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    emp_check(count_steps(widget, 100) == 10, "without a monitor, a value changes each 10 ms");
    emp_system_set_frame_period(20);
    run(10); /* The next frame reads the new period. */
    emp_check(count_steps(widget, 100) == 5 && red(widget) == 105, "a slower monitor gets fewer values");
    emp_system_set_frame_period(10);
    run(20);
    emp_check(count_steps(widget, 100) == 10 && red(widget) == 165, "a faster monitor gets more values");
    emp_system_set_frame_period(30);
    run(10);
    emp_check(count_steps(widget, 60) == 2 && red(widget) == 200, "the end does not depend on the monitor");
    check_idle();
    emp_system_set_frame_period(0);
    lv_obj_clean(emp_test_screen());
}

/* --- Before the first frame --- */

static void check_first_frame(void)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(widget);
    emp_check(emp_style_apply(widget, &fade) == EMP_OK, "the widget accepts the style");
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    emp_check(red(widget) == 200, "a widget that the screen did not show yet starts without a transition");
    lv_obj_clean(emp_test_screen());
}

/* --- Changes from outside --- */

static void check_new_style(void)
{
    static const emp_style_t other = {.bg = EMP_RGB(0x0000C8), .hover = {.bg = EMP_RGB(0x00C800)}};
    lv_obj_t *widget = add_widget(&fade);
    point_at_widget(true);
    run(50);
    emp_check(emp_style_apply(widget, &other) == EMP_OK && background(widget) == 0x00C800U,
              "a new style applies immediately");
    check_idle();
    point_at_widget(false);
    run(50);
    emp_check(emp_style_remove(widget, &other) == EMP_OK && red(widget) == 0, "the removal of a style is immediate");
    check_idle();
    point_at_widget(true);
    run(50);
    emp_check(emp_style_remove(widget, &fade) == EMP_OK, "the widget loses its last style");
    check_idle();
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

static void check_new_scale(void)
{
    static const emp_style_t style = {.w = 20, .h = 10, .transition = EMP_TRANSITION_ALL, .duration = 100,
                                      .ease = EMP_EASE_LINEAR, .hover = {.w = 30}};
    lv_obj_t *widget = add_widget(&style);
    use_style_size(widget);
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    run(50);
    emp_check(emp_test_set_scale(2.0f) == EMP_OK, "the display gets a new scale");
    run(0);
    emp_check(lv_obj_get_width(widget) == 240, "the widget gets its size for the new scale immediately");
    check_idle();
    emp_check(emp_test_set_scale(1.0f) == EMP_OK, "the display gets its old scale");
    lv_obj_clean(emp_test_screen());
}

static void check_new_theme(void)
{
    static const emp_style_t style = {.bg = EMP_BACKGROUND, .transition = EMP_TRANSITION_COLORS, .duration = 100,
                                      .hover = {.bg = EMP_FOREGROUND}};
    lv_obj_t *widget = add_widget(&style);
    lv_obj_t *second = add_widget(&style);
    const uint32_t light = background(second);
    point_at_widget(false);
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    run(50);
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK, "the app changes the theme");
    const emp_color_t token = EMP_FOREGROUND;
    lv_color32_t value = {0};
    emp_check(emp_color_resolve(token, &value) == EMP_OK &&
                  lv_color_eq(lv_obj_get_style_bg_color(widget, LV_PART_MAIN),
                              lv_color_make(value.red, value.green, value.blue)),
              "a transition that runs ends with the color of the new theme");
    emp_check(background(second) != light, "a new theme applies immediately to all other widgets");
    check_idle();
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK, "the app changes the theme back");
    lv_obj_clean(emp_test_screen());
}

static void check_deletion(void)
{
    (void)add_widget(&fade);
    point_at_widget(true);
    run(50);
    emp_check(count_timers() == 1U, "a transition has one timer");
    lv_obj_clean(emp_test_screen());
    run(20);
    check_idle();

    lv_obj_t *widget = add_widget(&fade);
    point_at_widget(false);
    point_at_widget(true);
    run(50);
    lv_obj_remove_style_all(widget);
    run(100);
    check_idle();
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

static void delete_other(lv_event_t *event)
{
    lv_obj_t **other = lv_event_get_user_data(event);
    if (*other != NULL) {
        lv_obj_t *widget = *other;
        *other = NULL;
        lv_obj_delete(widget);
    }
}

/* The size of the first widget changes, and its event deletes a different widget that also has a transition. */
static void check_deletion_in_event(void)
{
    static const emp_style_t style = {.w = 10, .h = 10, .transition = EMP_TRANSITION_ALL, .duration = 100,
                                      .hover = {.w = 30}};
    lv_obj_t *widgets[3];
    for (size_t i = 0; i < 3; i++) {
        widgets[i] = add_widget(&style);
        use_style_size(widgets[i]);
    }
    run(20);
    for (size_t i = 0; i < 3; i++) {
        lv_obj_add_state(widgets[i], LV_STATE_HOVERED);
    }
    emp_check(lv_obj_add_event_cb(widgets[1], delete_other, LV_EVENT_STYLE_CHANGED, &widgets[0]) != NULL &&
                  lv_obj_add_event_cb(widgets[1], delete_other, LV_EVENT_STYLE_CHANGED, &widgets[2]) != NULL,
              "the test adds its events");
    run(200);
    emp_check(widgets[0] == NULL && widgets[2] == NULL && lv_obj_get_width(widgets[1]) == 120,
              "the transition of the other widget continues to its end");
    check_idle();
    lv_obj_clean(emp_test_screen());
}

/* --- Cost --- */

static void count_event(lv_event_t *event)
{
    uint32_t *count = lv_event_get_user_data(event);
    (*count)++;
}

static void check_cost(void)
{
    lv_obj_t *widget = add_widget(&fade);
    point_at_widget(true);
    run(200);
    point_at_widget(false);
    run(200);
    uint32_t layouts = 0;
    emp_check(lv_obj_add_event_cb(widget, count_event, LV_EVENT_STYLE_CHANGED, &layouts) != NULL,
              "the test counts the changes");
    const uint64_t before = emp_test_own_allocation_count();
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    const uint32_t first_layouts = layouts; /* LVGL does this for each new state. */
    run(200);
    emp_check(layouts == first_layouts, "a transition of a color calculates no new layout");
    lv_obj_remove_state(widget, LV_STATE_HOVERED);
    run(200);
    emp_check(emp_test_own_allocation_count() == before, "a later transition allocates nothing in Empennage");
    lv_obj_clean(emp_test_screen());
}

/* LVGL allocates and releases memory for the overlay. The memory in use must stay the same. */
static void check_many_widgets(void)
{
    enum { COUNT = 40 };
    lv_obj_t *widgets[COUNT];
    for (size_t i = 0; i < COUNT; i++) {
        widgets[i] = add_widget(&fade);
    }
    for (size_t i = 0; i < COUNT; i++) {
        lv_obj_add_state(widgets[i], LV_STATE_HOVERED);
    }
    run(50);
    bool is_equal = count_timers() == 1U;
    for (size_t i = 0; i < COUNT; i++) {
        is_equal = is_equal && red(widgets[i]) == 100;
    }
    emp_check(is_equal, "many widgets change at the same time with one timer");
    run(50);
    check_idle();
    lv_obj_clean(emp_test_screen());
}

int main(void)
{
    start_app(false);
    check_direction();
    check_no_jump();
    check_other_state();
    check_block_without_transition();
    check_frame_period();
    check_first_frame();
    check_new_style();
    check_new_scale();
    check_new_theme();
    check_deletion();
    check_deletion_in_event();
    check_cost();
    check_many_widgets();
    lv_obj_t *last = add_widget(&fade);
    lv_obj_add_state(last, LV_STATE_HOVERED);
    run(50);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops during a transition");
    return emp_check_exit_code();
}
