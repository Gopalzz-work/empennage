/* A callback of an app with a window calls emp_stop while emp_run runs. */

#include "real_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

typedef struct app {
    emp_window_t *window;
    lv_obj_t *button;
    unsigned int stops;
} app_t;

static void stop_app(app_t *app)
{
    app->stops++;
    emp_check(emp_stop() == EMP_OK, "a callback can stop the app");
    emp_check(emp_stop() == EMP_OK, "a second call has no effect");
    emp_check(lv_obj_is_valid(app->button), "the widgets are valid until the event ends");
}

/* --- Places --- */

static void stop_in_widget(lv_event_t *event)
{
    stop_app(lv_event_get_user_data(event));
}

static void stop_in_message(void *data)
{
    stop_app(data);
}

static bool stop_in_on_close(emp_window_t *window, void *user_data)
{
    app_t *app = user_data;
    emp_check(window == app->window, "on_close gets its window");
    stop_app(app);
    return false; /* The window closes nevertheless. */
}

static void push_click(app_t *app)
{
    (void)app;
    const SDL_WindowID window = SDL_GetWindowID(emp_test_system_window());
    SDL_Event press = {
        .button = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN, .windowID = window, .button = SDL_BUTTON_LEFT, .down = true,
                   .x = 10.0f, .y = 10.0f},
    };
    SDL_Event release = press;
    release.button.type = SDL_EVENT_MOUSE_BUTTON_UP;
    release.button.down = false;
    emp_check(SDL_PushEvent(&press) && SDL_PushEvent(&release), "SDL3 accepts a click");
}

static void push_message(app_t *app)
{
    emp_check(emp_post(stop_in_message, app) == EMP_OK, "the message is accepted");
}

static void push_close(app_t *app)
{
    (void)app;
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED, .windowID = SDL_GetWindowID(emp_test_system_window())},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts a request to close the window");
}

/* SDL3 sends this event during a drag, and then still uses its window and its event queue. */
static void push_live_size(app_t *app)
{
    push_message(app);
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_EXPOSED, .windowID = SDL_GetWindowID(emp_test_system_window()), .data1 = 1},
    };
    emp_check(SDL_PushEvent(&event) && app->stops == 1U, "the message runs without the event loop");
    emp_check(lv_is_initialized() && emp_test_system_window() != NULL, "the stop waits until SDL3 completes the event");
}

static void check_place(void (*push)(app_t *app))
{
    app_t app = {0};
    emp_test_start_window_app();
    const emp_window_desc_t desc = {
        .title = "Empennage stop test", .width = 320, .height = 240, .on_close = stop_in_on_close, .user_data = &app};
    emp_check(emp_window_open(&desc, &app.window) == EMP_OK, "a window opens");
    app.button = lv_button_create(emp_window_screen(app.window));
    lv_obj_set_size(app.button, lv_pct(100), lv_pct(100));
    emp_check(lv_obj_add_event_cb(app.button, stop_in_widget, LV_EVENT_CLICKED, &app) != NULL,
              "the button accepts a callback");
    emp_test_run_window(50); /* The button gets its position. */

    push(&app);
    emp_check(emp_run() == EMP_OK && app.stops == 1U, "the callback ends emp_run");
    emp_check(emp_quit() == EMP_ERROR_NOT_STARTED && SDL_WasInit(0) == 0U, "nothing runs after emp_run");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    check_place(push_click);
    check_place(push_message);
    check_place(push_close);
    check_place(push_live_size);
    return emp_check_exit_code();
}
