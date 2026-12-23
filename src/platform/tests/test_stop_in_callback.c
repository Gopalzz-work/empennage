/* A callback calls emp_stop. The app then stops when the current event ends. test_stop_window.c does the same in emp_run. */

#include "test_thread.h"

#include <emp_internal/input.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

typedef struct app {
    emp_window_t *window;
    lv_obj_t *button;
    unsigned int stops;
    unsigned int messages;
    emp_result_t post_result;
} app_t;

/* --- The time between the call and the stop --- */

static void count_message(void *data)
{
    app_t *app = data;
    app->messages++;
    emp_check(lv_obj_is_valid(app->button), "a late message can use the widgets");
    emp_check(emp_post(count_message, app) == EMP_ERROR_NOT_STARTED, "the queue is closed during the stop");
    emp_check(emp_stop() == EMP_OK, "a message handler that the stop runs can call emp_stop");
}

static void send_message(void *data)
{
    app_t *app = data;
    app->post_result = emp_post(count_message, app);
}

static void stop_app(app_t *app)
{
    app->stops++;
    emp_check(emp_stop() == EMP_OK && emp_stop() == EMP_OK, "a callback can stop the app, also two times");
    emp_check(lv_obj_is_valid(app->button), "the widgets are valid until the event ends");
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_NOT_STARTED && window == NULL, "no window opens after emp_stop");
    emp_check(emp_start(NULL) == EMP_ERROR_ALREADY_STARTED, "the app starts again only after the event");
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, send_message, app);
    emp_test_thread_join(&thread);
    emp_check(app->post_result == EMP_OK && app->messages == 0U, "the queue is open until the event ends");
}

/* --- Places --- */

static void stop_in_widget(lv_event_t *event)
{
    stop_app(lv_event_get_user_data(event));
}

static void stop_in_timer(lv_timer_t *timer)
{
    stop_app(lv_timer_get_user_data(timer));
}

static void stop_in_message(void *data)
{
    stop_app(data);
}

static bool stop_in_on_close(emp_window_t *window, void *user_data)
{
    (void)window;
    stop_app(user_data);
    return false;
}

static void click(app_t *app)
{
    emp_check(emp_test_click(app->button) == EMP_OK, "the user clicks the button");
}

static void run_timer(app_t *app)
{
    lv_timer_set_repeat_count(lv_timer_create(stop_in_timer, 20, app), 1);
    emp_check(emp_test_run(100) == EMP_OK, "the test app runs until the stop");
}

static void send(app_t *app)
{
    emp_check(emp_post(stop_in_message, app) == EMP_OK && emp_test_run(100) == EMP_OK, "the test app handles the message");
}

static void request_close(app_t *app)
{
    emp_check(emp_window_input(app->window, &(emp_input_t){.kind = EMP_INPUT_CLOSE}) == EMP_OK,
              "the user closes the window");
}

static void check_place(void (*cause_stop)(app_t *app))
{
    app_t app = {0};
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    const emp_window_desc_t desc = {.width = 200, .height = 100, .on_close = stop_in_on_close, .user_data = &app};
    emp_check(emp_window_open(&desc, &app.window) == EMP_OK && emp_test_select_window(app.window) == EMP_OK,
              "a window opens");
    app.button = lv_button_create(emp_test_screen());
    emp_check(lv_obj_add_event_cb(app.button, stop_in_widget, LV_EVENT_CLICKED, &app) != NULL,
              "the button accepts a callback");
    emp_check(emp_test_run(20) == EMP_OK, "the test app runs");

    cause_stop(&app);
    emp_check(app.stops == 1U && app.messages == 1U, "the stop handles the late message");
    emp_check(emp_quit() == EMP_ERROR_NOT_STARTED && !lv_is_initialized(), "nothing runs after the event");
    emp_check(emp_test_run(100) == EMP_ERROR_NOT_STARTED && emp_test_text("a") == EMP_ERROR_NOT_STARTED,
              "the test app cannot continue");
    emp_check(emp_test_stop() == EMP_ERROR_NOT_STARTED, "the test app is stopped already");
}

/* --- Deleted widgets --- */

static void stop_at_delete(lv_event_t *event)
{
    unsigned int *stops = lv_event_get_user_data(event);
    (*stops)++;
    emp_check(emp_stop() == EMP_OK, "the callback of a deleted widget can call emp_stop");
}

static void check_delete(void)
{
    unsigned int stops = 0;
    emp_window_t *window = NULL;
    emp_check(emp_test_start(NULL) == EMP_OK && emp_window_open(NULL, &window) == EMP_OK, "a window opens");
    /* The first callback stops the app, and the second one runs during this stop. */
    emp_check(lv_obj_add_event_cb(lv_obj_create(emp_window_screen(window)), stop_at_delete, LV_EVENT_DELETE, &stops) != NULL &&
                  lv_obj_add_event_cb(lv_obj_create(emp_test_screen()), stop_at_delete, LV_EVENT_DELETE, &stops) != NULL,
              "the widgets accept a callback");
    emp_check(emp_window_close(window) == EMP_OK && stops == 2U, "a closed window stops the app");
    emp_check(!lv_is_initialized() && emp_test_stop() == EMP_ERROR_NOT_STARTED, "the app is stopped");
}

int main(void)
{
    check_place(click);
    check_place(run_timer);
    check_place(send);
    check_place(request_close);
    check_delete();
    emp_check(emp_test_start(NULL) == EMP_OK && emp_test_run(20) == EMP_OK && emp_test_stop() == EMP_OK,
              "the app starts again");
    return emp_check_exit_code();
}
