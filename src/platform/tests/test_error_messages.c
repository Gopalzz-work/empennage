/* Each error of the app gives an error code and a message in the log. docs/errors.md tells the app developer to read it. */

#include <emp_internal/input.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <stddef.h>
#include <stdio.h>

static unsigned int message_count;
static emp_window_t *closed_window;
static lv_obj_t *other_widget; /* in a window that the test does not select */

static void count_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    message_count += level == EMP_LOG_ERROR && message[0] != '\0' ? 1U : 0U;
}

static emp_result_t open_without_place(void)
{
    return emp_window_open(NULL, NULL);
}

static emp_result_t copy_nothing(void)
{
    return emp_clipboard_set_text(NULL);
}

static emp_result_t paste_without_buffer(void)
{
    return emp_clipboard_text(NULL, 10, NULL);
}

static emp_result_t ask_without_place(void)
{
    return emp_renderer_info(NULL);
}

static emp_result_t use_wrong_group(void)
{
    return emp_display_set_focus_group(lv_obj_get_display(emp_test_screen()), NULL);
}

static emp_result_t use_wrong_display(void)
{
    return emp_display_set_cancel_widget(NULL, NULL);
}

static emp_result_t use_wrong_display_for_enter(void)
{
    return emp_display_set_enter_widget(NULL, NULL);
}

static emp_result_t send_no_text(void)
{
    return emp_test_text(NULL);
}

static emp_result_t select_closed_window(void)
{
    return emp_test_select_window(closed_window);
}

static emp_result_t resize_to_nothing(void)
{
    return emp_test_resize(0, 100);
}

static emp_result_t click_nothing(void)
{
    return emp_test_click(NULL);
}

static emp_result_t click_in_other_window(void)
{
    return emp_test_click(other_widget);
}

static emp_result_t click_outside(void)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_set_pos(widget, 5000, 5000);
    const emp_result_t result = emp_test_click(widget);
    lv_obj_delete(widget);
    return result;
}

static const struct {
    const char *name;
    emp_result_t (*function)(void);
} calls[] = {
    {"emp_window_open without a place for the window", open_without_place},
    {"emp_clipboard_set_text without a text", copy_nothing},
    {"emp_clipboard_text without a buffer", paste_without_buffer},
    {"emp_renderer_info without a place for the result", ask_without_place},
    {"emp_display_set_focus_group with a wrong group", use_wrong_group},
    {"emp_display_set_cancel_widget with a wrong display", use_wrong_display},
    {"emp_display_set_enter_widget with a wrong display", use_wrong_display_for_enter},
    {"emp_test_text without a text", send_no_text},
    {"emp_test_select_window with a closed window", select_closed_window},
    {"emp_test_resize with a wrong size", resize_to_nothing},
    {"emp_test_click without a widget", click_nothing},
    {"emp_test_click with a widget of a different window", click_in_other_window},
    {"emp_test_click outside the window", click_outside},
};

static void check_limit(void)
{
    emp_window_t *window = NULL;
    emp_result_t result = EMP_OK;
    for (int i = 0; i < EMP_WINDOWS_MAX && result == EMP_OK; i++) {
        result = emp_window_open(NULL, &window);
    }
    emp_check(result == EMP_ERROR_LIMIT_REACHED && message_count == 1U, "the limit of the windows gives one message");
}

int main(void)
{
    emp_window_t *other_window = NULL;
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_window_open(NULL, &closed_window) == EMP_OK && emp_window_open(NULL, &other_window) == EMP_OK,
              "two windows open");
    other_widget = lv_obj_create(emp_window_screen(other_window));
    emp_check(emp_window_close(closed_window) == EMP_OK, "one window closes");
    emp_log_set(count_message, NULL);
    for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
        message_count = 0;
        emp_check(calls[i].function() == EMP_ERROR_INVALID_ARGUMENT, calls[i].name);
        char description[128];
        (void)snprintf(description, sizeof(description), "%s gives one message", calls[i].name);
        emp_check(message_count == 1U, description);
    }
    message_count = 0;
    check_limit();
    emp_log_set(NULL, NULL);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
