/* The test app: time, frames, sizes, errors and more than one start. */

#include <emp_internal/log.h>
#include <emp_internal/render_driver.h>
#include <emp_internal/system.h>
#include <empennage/display.h>
#include <empennage/testkit.h>
#include <lvgl.h>

static void count_timer(lv_timer_t *timer)
{
    unsigned int *count = lv_timer_get_user_data(timer);
    (*count)++;
}

static void check_before_start(void)
{
    emp_check(emp_test_run(10) == EMP_ERROR_NOT_STARTED, "time needs a running app");
    emp_check(emp_test_mouse_move(1, 1) == EMP_ERROR_NOT_STARTED, "input needs a running app");
    emp_check(emp_test_set_scale(2.0f) == EMP_ERROR_NOT_STARTED, "a scale needs a running app");
    emp_check(emp_test_screen() == NULL, "without an app there is no screen");
    emp_check(emp_test_stop() == EMP_ERROR_NOT_STARTED, "a stop needs a running app");
}

static void check_time(void)
{
    unsigned int count = 0;
    lv_timer_t *timer = lv_timer_create(count_timer, 100, &count);
    const uint32_t start = lv_tick_get();
    emp_check(emp_test_run(0) == EMP_OK && lv_tick_get() == start, "a run of 0 ms does not move the time");
    emp_check(emp_test_run(1000) == EMP_OK, "the app runs for one second");
    emp_check(lv_tick_get() == start + 1000U, "the time moves by the requested value");
    emp_check(count == 10U, "a timer of 100 ms runs 10 times in one second");
    emp_check(emp_test_run(3) == EMP_OK && lv_tick_get() == start + 1003U, "a run can be shorter than a frame");
    lv_timer_delete(timer);
}

static void check_frames(void)
{
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_set_size(box, 50, 50);
    emp_check(emp_test_run(20) == EMP_OK, "the app draws the widget");
    const uint32_t count = emp_test_frame_count();
    emp_check(count > 0U, "the test can count the frames");
    emp_check(emp_test_run(1000) == EMP_OK && emp_test_frame_count() == count, "an idle app draws no frame");
    lv_obj_set_x(box, 10);
    emp_check(emp_test_run(1000) == EMP_OK && emp_test_frame_count() == count + 1U, "one change is one frame");
    lv_obj_delete(box);
}

static void check_size(void)
{
    const lv_display_t *display = lv_obj_get_display(emp_test_screen());
    emp_check(lv_display_get_horizontal_resolution(display) == 600 && lv_display_get_vertical_resolution(display) == 300,
              "the display has the logical size multiplied by the scale");
    emp_check(emp_display_scale(display) == 1.5f, "the display has the scale of the description");
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_set_size(box, LV_PCT(50), 20);

    emp_check(emp_test_resize(200, 100) == EMP_OK && emp_test_run(0) == EMP_OK, "the size of the window changes");
    emp_check(lv_obj_get_width(box) == 150, "the layout uses the new size");
    emp_check(emp_test_set_scale(2.0f) == EMP_OK && emp_test_run(0) == EMP_OK, "the scale changes");
    emp_check(lv_display_get_horizontal_resolution(display) == 400 && lv_display_get_vertical_resolution(display) == 200,
              "the logical size stays the same");
    emp_check(emp_test_resize(0, 100) == EMP_ERROR_INVALID_ARGUMENT, "a size of 0 is an error");
    emp_check(emp_test_set_scale(100.0f) == EMP_ERROR_INVALID_ARGUMENT, "a very large scale is an error");
    lv_obj_delete(box);
}

/* The test has its own log function. It must not lose a validation message. This is the last check, because the
 * failure is intentional. */
static void ignore_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)level;
    (void)message;
    (void)user_data;
}

static bool validation_message_fails(void)
{
    const bool passed_before = emp_check_exit_code() == 0;
    emp_log_set(ignore_message, NULL);
    emp_log(EMP_LOG_ERROR, "an error of the app");
    const bool passed_after_error = emp_check_exit_code() == 0;
    emp_log(EMP_LOG_ERROR, EMP_VALIDATION_PREFIX "this message is intentional");
    const bool failed_after_validation = emp_check_exit_code() != 0;
    emp_log_set(NULL, NULL);
    return passed_before && passed_after_error && failed_after_validation;
}

int main(void)
{
    check_before_start();
    const emp_test_desc_t desc = {.width = 400, .height = 200, .scale = 1.5f, .reduced_motion = true};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    emp_check(emp_test_start(NULL) == EMP_ERROR_ALREADY_STARTED, "a second start is an error");
    emp_check(emp_system_reduced_motion(), "the system asks for less motion");
    check_time();
    check_frames();
    check_size();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");

    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts again");
    emp_check(!emp_system_reduced_motion(), "the second app has its own description");
    emp_check(lv_obj_get_width(emp_test_screen()) == 800, "the default width is 800");
    const bool validation_fails = validation_message_fails();
    const bool stops = emp_test_stop() == EMP_OK;
    return validation_fails && stops ? 0 : 1;
}
