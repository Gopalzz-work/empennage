/* An app opens, uses and closes more than one window. */

#include <emp_internal/input.h>
#include <empennage/display.h>
#include <empennage/limits.h>
#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>

typedef struct app {
    emp_window_t *window;
    unsigned int clicks;
    unsigned int close_requests;
    bool permits_close;
} app_t;

static bool answer_close(emp_window_t *window, void *user_data)
{
    app_t *app = user_data;
    app->close_requests += window == app->window ? 1U : 0U;
    return app->permits_close;
}

static void close_window(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    app->clicks++;
    emp_check(emp_window_close(app->window) == EMP_OK, "a callback can close its own window");
    emp_check(emp_window_screen(app->window) == NULL, "the app cannot use the window after that");
}

static void check_open(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a window without a description opens");
    const lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    emp_check(lv_display_get_horizontal_resolution(display) == 800 && lv_display_get_vertical_resolution(display) == 600,
              "the default size is 800 x 600");
    emp_check(emp_window_set_size(window, 300, 200) == EMP_OK, "the size can change");
    emp_check(lv_display_get_horizontal_resolution(display) == 300 && lv_display_get_vertical_resolution(display) == 200,
              "the display has the new size");
    emp_check(emp_window_set_title(window, "Title") == EMP_OK, "the title can change");
    emp_check(emp_window_set_size(window, 0, 200) == EMP_ERROR_INVALID_ARGUMENT, "a size of 0 is an error");
    emp_check(emp_window_set_size(window, 100000, 200) == EMP_ERROR_INVALID_ARGUMENT, "a very large size is an error");
    emp_check(emp_window_close(window) == EMP_OK, "the window closes");
    emp_check(emp_window_close(window) == EMP_ERROR_INVALID_ARGUMENT, "a closed window cannot close again");
    emp_check(emp_window_screen(window) == NULL, "a closed window has no screen");
    emp_check(emp_window_open(&(emp_window_desc_t){.width = -1}, &window) == EMP_ERROR_INVALID_ARGUMENT &&
                  window == NULL,
              "a negative size is an error");
    emp_check(emp_window_open(NULL, NULL) == EMP_ERROR_INVALID_ARGUMENT, "a missing result pointer is an error");
}

/* There is no monitor, but a test of an app can check the position that the app saves. */
static void check_position(void)
{
    emp_window_t *window = NULL;
    int32_t x = 1;
    int32_t y = 1;
    emp_check(emp_window_open(NULL, &window) == EMP_OK && emp_window_position(window, &x, &y) == EMP_OK && x == 0 && y == 0,
              "the position of a window without a description is 0, 0");
    emp_check(emp_window_set_position(window, -20, 30) == EMP_OK && emp_window_position(window, &x, &y) == EMP_OK &&
                  x == -20 && y == 30,
              "the position can change");
    emp_check(emp_window_position(window, NULL, &y) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_window_position(window, &x, NULL) == EMP_ERROR_INVALID_ARGUMENT,
              "a missing result pointer is an error");
    emp_check(emp_window_set_position(window, 1000001, 0) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_window_set_position(window, 0, -1000001) == EMP_ERROR_INVALID_ARGUMENT,
              "a position far away is an error");
    emp_check(emp_window_close(window) == EMP_OK, "the window closes");
    emp_check(emp_window_position(window, &x, &y) == EMP_ERROR_INVALID_ARGUMENT, "a closed window has no position");

    emp_window_desc_t desc = {.has_position = true, .x = 40, .y = 50};
    emp_check(emp_window_open(&desc, &window) == EMP_OK && emp_window_position(window, &x, &y) == EMP_OK && x == 40 &&
                  y == 50,
              "a window opens at its position");
    emp_check(emp_window_close(window) == EMP_OK, "the window closes");
    desc.x = INT32_MAX;
    emp_check(emp_window_open(&desc, &window) == EMP_ERROR_INVALID_ARGUMENT, "a window cannot open far away");
}

/* LVGL has rules that use its default display. The input must go to the correct window also without them. */
static void check_input_of_second_window(void)
{
    app_t app = {0};
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 400, .height = 300}, &app.window) == EMP_OK,
              "a second window opens");
    lv_obj_t *button = lv_button_create(emp_window_screen(app.window));
    emp_check(lv_obj_add_event_cb(button, close_window, LV_EVENT_CLICKED, &app) != NULL, "the button accepts a callback");

    emp_check(emp_test_click(button) == EMP_ERROR_INVALID_ARGUMENT, "the button is not in the selected window");
    emp_check(emp_test_select_window(app.window) == EMP_OK, "the test selects the second window");
    emp_check(emp_test_run(20) == EMP_OK, "the app runs");
    emp_check(emp_test_mouse_move(5, 5) == EMP_OK && lv_obj_has_state(button, LV_STATE_HOVERED),
              "the hover state is in the correct window");
    emp_check(emp_test_click(button) == EMP_OK && app.clicks == 1U, "the click goes to the second window");
    emp_check(emp_test_mouse_move(5, 5) == EMP_ERROR_INVALID_ARGUMENT, "the window is closed after the callback");
    emp_check(emp_test_select_window(app.window) == EMP_ERROR_INVALID_ARGUMENT, "the test cannot select it again");
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test selects the first window");
    emp_check(emp_test_run(20) == EMP_OK, "the app runs without the second window");
}

static void check_close_by_user(void)
{
    app_t app = {0};
    const emp_window_desc_t desc = {.on_close = answer_close, .user_data = &app};
    const emp_input_t close = {.kind = EMP_INPUT_CLOSE};
    emp_check(emp_window_open(&desc, &app.window) == EMP_OK, "a window opens");
    emp_check(emp_window_input(app.window, &close) == EMP_OK && app.close_requests == 1U, "the app gets the question");
    emp_check(emp_window_screen(app.window) != NULL, "the app can keep the window open");
    app.permits_close = true;
    emp_check(emp_window_input(app.window, &close) == EMP_OK && app.close_requests == 2U, "the user asks again");
    emp_check(emp_window_screen(app.window) == NULL, "the window closes");
}

static void check_limit(void)
{
    emp_window_t *windows[EMP_WINDOWS_MAX] = {0};
    emp_result_t result = EMP_OK;
    int count = 0;
    while (result == EMP_OK && count < EMP_WINDOWS_MAX) {
        result = emp_window_open(&(emp_window_desc_t){.width = 10, .height = 10}, &windows[count]);
        count += result == EMP_OK ? 1 : 0;
    }
    emp_check(result == EMP_ERROR_LIMIT_REACHED && count == EMP_WINDOWS_MAX - 1, "the number of windows has a limit");
    emp_check(emp_window_close(windows[3]) == EMP_OK && emp_window_open(NULL, &windows[3]) == EMP_OK,
              "a closed window gives its place to a new window");
    /* emp_test_stop closes the other windows. */
}

int main(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_NOT_STARTED, "a window needs emp_start");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_open();
    check_position();
    check_input_of_second_window();
    check_close_by_user();
    check_limit();
    emp_check(emp_run() == EMP_ERROR_NOT_SUPPORTED, "a windowless app has no event loop");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
