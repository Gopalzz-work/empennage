/* The user moves a window to monitors with different scales. The size stays the same in logical pixels. */

#include <empennage/display.h>
#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>

typedef struct counts {
    unsigned int clicks;
    unsigned int changes;
} counts_t;

static void count_click(lv_event_t *event)
{
    counts_t *counts = lv_event_get_user_data(event);
    counts->clicks++;
}

static void count_change(lv_event_t *event)
{
    counts_t *counts = lv_event_get_user_data(event);
    counts->changes++;
}

static bool has_size(const lv_display_t *display, int32_t width, int32_t height)
{
    return lv_display_get_horizontal_resolution(display) == width && lv_display_get_vertical_resolution(display) == height;
}

static void check_monitors(void)
{
    static const struct {
        float scale;
        int32_t width; /* display pixels */
        int32_t height;
    } monitors[] = {
        {1.25F, 401, 301}, {1.5F, 482, 362}, {1.0F, 321, 241}, {1.75F, 562, 422}, {2.0F, 642, 482}, {1.0F, 321, 241},
    };
    counts_t counts = {0};
    lv_display_t *display = lv_obj_get_display(emp_test_screen());
    emp_check(lv_display_add_event_cb(display, count_change, LV_EVENT_RESOLUTION_CHANGED, &counts) != NULL,
              "the display accepts a callback");
    for (size_t i = 0; i < sizeof(monitors) / sizeof(monitors[0]); i++) {
        counts.changes = 0;
        emp_check(emp_test_set_scale(monitors[i].scale) == EMP_OK && emp_test_run(20) == EMP_OK, "the scale changes");
        emp_check(emp_display_scale(display) == monitors[i].scale, "the display has the scale of the monitor");
        emp_check(has_size(display, monitors[i].width, monitors[i].height), "the logical size stays the same");
        emp_check(counts.changes > 0U, "the app gets an event");
    }
    (void)lv_display_remove_event_cb_with_user_data(display, count_change, &counts);
}

/* The sizes of a plain LVGL widget are display pixels. The position of the input is in logical pixels. */
static void check_input(void)
{
    counts_t counts = {0};
    lv_obj_t *button = lv_button_create(emp_test_screen());
    lv_obj_set_pos(button, 125, 125);
    lv_obj_set_size(button, 125, 125);
    emp_check(lv_obj_add_event_cb(button, count_click, LV_EVENT_CLICKED, &counts) != NULL, "the button accepts a callback");
    emp_check(emp_test_set_scale(1.25F) == EMP_OK && emp_test_run(20) == EMP_OK, "the scale is 1.25");
    emp_check(emp_test_touch(1, true, 101, 101) == EMP_OK && emp_test_touch(1, false, 199, 199) == EMP_OK &&
                  counts.clicks == 1U,
              "a finger clicks inside of the button");
    emp_check(emp_test_touch(1, true, 99, 99) == EMP_OK && emp_test_touch(1, false, 99, 99) == EMP_OK &&
                  counts.clicks == 1U,
              "a finger beside the button does not click it");
    emp_check(emp_test_click(button) == EMP_OK && counts.clicks == 2U, "the mouse clicks the button");
    lv_obj_delete(button);
}

static void check_second_window(void)
{
    emp_window_t *window = NULL;
    lv_display_t *first = lv_obj_get_display(emp_test_screen());
    emp_check(emp_test_set_scale(1.5F) == EMP_OK, "the first window has a scale of 1.5");
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &window) == EMP_OK &&
                  emp_test_select_window(window) == EMP_OK && emp_test_set_scale(1.25F) == EMP_OK,
              "a second window is on a different monitor");
    const lv_display_t *second = lv_obj_get_display(emp_window_screen(window));
    emp_check(emp_display_scale(first) == 1.5F && emp_display_scale(second) == 1.25F, "each window has its own scale");
    emp_check(has_size(second, 250, 125), "the second window has its logical size");
    emp_check(emp_window_set_size(window, 400, 200) == EMP_OK && has_size(second, 500, 250),
              "the app changes the size in logical pixels");
    emp_check(emp_test_set_scale(1.0F) == EMP_OK && has_size(second, 400, 200), "the new size stays the same");
    emp_check(emp_test_set_scale(0.0F) == EMP_ERROR_INVALID_ARGUMENT && emp_display_scale(second) == 1.0F,
              "a scale of 0 is an error");
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the second window closes");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 321, .height = 241}) == EMP_OK, "the test app starts");
    check_monitors();
    check_input();
    check_second_window();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
