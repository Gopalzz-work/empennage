#include "transition_check.h"

#include <empennage/testkit.h>
#include <stddef.h>

void start_app(bool reduced_motion)
{
    const emp_test_desc_t desc = {.width = 320, .height = 240, .reduced_motion = reduced_motion};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
}

void run(uint32_t milliseconds)
{
    emp_check(emp_test_run(milliseconds) == EMP_OK, "the app runs");
}

lv_obj_t *add_widget(const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(widget);
    lv_obj_set_pos(widget, 40, 40);
    lv_obj_set_size(widget, 100, 40);
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    run(20);
    return widget;
}

void use_style_size(lv_obj_t *widget)
{
    (void)lv_obj_remove_local_style_prop(widget, LV_STYLE_WIDTH, LV_PART_MAIN);
    (void)lv_obj_remove_local_style_prop(widget, LV_STYLE_HEIGHT, LV_PART_MAIN);
}

uint32_t background(const lv_obj_t *widget)
{
    return lv_color_to_u32(lv_obj_get_style_bg_color(widget, LV_PART_MAIN)) & 0xFFFFFFU;
}

void point_at_widget(bool over_widget)
{
    emp_check((over_widget ? emp_test_mouse_move(60, 60) : emp_test_mouse_move(300, 200)) == EMP_OK,
              "the user moves the mouse");
}

bool is_near(int32_t value, int32_t expected)
{
    return value >= expected - 1 && value <= expected + 1;
}

uint32_t count_timers(void)
{
    uint32_t count = 0;
    for (lv_timer_t *timer = lv_timer_get_next(NULL); timer != NULL; timer = lv_timer_get_next(timer)) {
        count += lv_timer_get_paused(timer) ? 0U : 1U;
    }
    return count;
}

void check_idle(void)
{
    run(20); /* the last change */
    const uint32_t frames = emp_test_frame_count();
    const uint64_t allocations = emp_test_allocation_count();
    run(500);
    emp_check(emp_test_frame_count() == frames, "an idle app draws no frame");
    emp_check(emp_test_allocation_count() == allocations, "an idle app allocates nothing");
    emp_check(count_timers() == 0U, "an idle app has no timer to wait for");
}
