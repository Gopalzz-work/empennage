/* Reduced motion: the setting of the system, and the selection of the app. */

#include "transition_check.h"

#include <empennage/testkit.h>
#include <stddef.h>

static const emp_style_t style = {
    .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_ALL, .duration = 100, .delay = 50, .ease = EMP_EASE_LINEAR,
    .hover = {.bg = EMP_RGB(0xC80000), .opacity = 50},
};

/* Returns true if a new state applies without a transition. */
static bool is_immediate(void)
{
    lv_obj_t *widget = add_widget(&style);
    const uint32_t frames = emp_test_frame_count();
    point_at_widget(true);
    const bool result = background(widget) == 0xC80000U;
    if (result) {
        run(10);
        emp_check(emp_test_frame_count() == frames + 1U, "an immediate change is one frame");
        check_idle();
    }
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
    return result;
}

static void check_selection(void)
{
    emp_check(emp_motion_set(EMP_MOTION_FULL) == EMP_OK && !is_immediate(), "an app can force full motion");
    emp_check(emp_motion_set(EMP_MOTION_REDUCED) == EMP_OK && is_immediate(), "an app can force reduced motion");
    emp_check(emp_motion_set((emp_motion_t)3) == EMP_ERROR_INVALID_ARGUMENT && is_immediate(),
              "a wrong value changes nothing");
}

static void check_running_transition(void)
{
    emp_check(emp_motion_set(EMP_MOTION_FULL) == EMP_OK, "the app selects full motion");
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    run(100);
    emp_check(background(widget) == 0x640000U, "the transition runs");
    emp_check(emp_motion_set(EMP_MOTION_REDUCED) == EMP_OK && background(widget) == 0xC80000U,
              "a transition that runs goes to its end");
    check_idle();
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

int main(void)
{
    emp_check(emp_motion_set(EMP_MOTION_FULL) == EMP_ERROR_NOT_STARTED, "the setting needs a started app");
    start_app(false);
    emp_check(!is_immediate(), "a system without the setting has full motion");
    check_selection();
    check_running_transition();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");

    start_app(true);
    emp_check(is_immediate(), "the app follows the system, and the old selection ended with emp_stop");
    check_selection();
    emp_check(emp_motion_set(EMP_MOTION_SYSTEM) == EMP_OK && is_immediate(), "the app can follow the system again");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
