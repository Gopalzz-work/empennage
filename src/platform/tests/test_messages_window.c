/* Messages wake the event loop of an app with a window, and they cannot block it. */

#include "real_window.h"

#include <emp_internal/platform.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

enum {
    SEND_DELAY = 100,      /* milliseconds */
    STEP_TIME_MAX = 10000, /* An event loop that does not wake waits for this time. */
    CHAIN_TIME = 500
};

static void set_flag(void *data)
{
    bool *flag = data;
    *flag = true;
}

/* Does steps of the event loop until the message is handled. Returns the time in milliseconds. */
static uint64_t wait_for_message(const bool *handled)
{
    const uint64_t start_time = SDL_GetTicks();
    emp_result_t result = EMP_OK;
    while (result == EMP_OK && !*handled && SDL_GetTicks() - start_time < STEP_TIME_MAX) {
        result = emp_platform_step(STEP_TIME_MAX);
    }
    emp_check(result == EMP_OK && *handled, "the event loop handles the message");
    return SDL_GetTicks() - start_time;
}

static int SDLCALL send_later(void *data)
{
    SDL_Delay(SEND_DELAY);
    return (int)emp_post(set_flag, data);
}

static void check_wake(void)
{
    bool handled = false;
    int result = -1;
    SDL_Thread *thread = SDL_CreateThread(send_later, "sender", &handled);
    emp_check(thread != NULL, "a thread starts");
    const uint64_t time = wait_for_message(&handled);
    emp_check(time >= SEND_DELAY / 2 && time < STEP_TIME_MAX / 2, "a message wakes an idle event loop");
    SDL_WaitThread(thread, &result);
    emp_check(result == (int)EMP_OK, "the message is accepted");

    handled = false;
    emp_check(emp_post(set_flag, &handled) == EMP_OK, "the UI thread can send a message");
    /* The app can use SDL3 itself, thus it can remove the event that wakes the event loop. */
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    emp_check(wait_for_message(&handled) < STEP_TIME_MAX / 2, "the event loop does not wait if a message waits");
}

/* --- The user changes the size of the window --- */

static int SDLCALL send_now(void *data)
{
    return (int)emp_post(set_flag, data);
}

/* An app does this when its thread reports the end of its work. The thread can still be in emp_post. */
static void wait_for_sender(void *data)
{
    int result = -1;
    SDL_Thread *thread = SDL_CreateThread(send_now, "sender", data);
    emp_check(thread != NULL, "a thread starts");
    SDL_WaitThread(thread, &result);
    emp_check(result == (int)EMP_OK, "a handler can wait for a thread that sends a message");
}

/* SDL3 sends this event while Windows does not return to the event loop. test_drag_win32.c does it with a real drag. */
static void push_live_size(void)
{
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_EXPOSED, .windowID = SDL_GetWindowID(emp_test_system_window()), .data1 = 1},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts a window event");
}

static void check_live_size(void)
{
    bool handled = false;
    emp_check(emp_post(wait_for_sender, &handled) == EMP_OK, "the message is accepted");
    push_live_size();
    push_live_size();
    emp_check(handled, "messages run while the user changes the size");
}

/* --- Handlers that end the event loop --- */

static void quit(void *data)
{
    (void)data;
    emp_check(emp_quit() == EMP_OK, "a handler can call emp_quit");
}

static void close_window(void *data)
{
    emp_check(emp_window_close(data) == EMP_OK, "a handler can close a window");
}

static void check_quit(void)
{
    bool handled = false;
    emp_check(emp_post(quit, NULL) == EMP_OK && emp_post(set_flag, &handled) == EMP_OK, "the messages are accepted");
    emp_check(emp_run() == EMP_OK, "a handler ends emp_run");
    emp_check(emp_stop() == EMP_OK, "the app stops");
    emp_check(handled, "the message after emp_quit is not lost");
}

/* --- An endless chain of messages --- */

typedef struct chain {
    unsigned int handled;
    emp_result_t last_result;
} chain_t;

static void continue_chain(void *data)
{
    chain_t *chain = data;
    chain->handled++;
    chain->last_result = emp_post(continue_chain, chain);
}

static void count_frame(lv_event_t *event)
{
    unsigned int *frames = lv_event_get_user_data(event);
    (*frames)++;
}

static void change_label(lv_timer_t *timer)
{
    lv_label_set_text_fmt(lv_timer_get_user_data(timer), "%u", (unsigned int)SDL_GetTicks());
}

static void check_chain(const emp_window_t *window, chain_t *chain)
{
    unsigned int frames = 0;
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    emp_check(lv_display_add_event_cb(display, count_frame, LV_EVENT_RENDER_READY, &frames) != NULL,
              "the display accepts a callback");
    lv_timer_t *timer = lv_timer_create(change_label, 20, lv_label_create(emp_window_screen(window)));
    emp_check(emp_post(continue_chain, chain) == EMP_OK, "the first message is accepted");
    const uint64_t start_time = SDL_GetTicks();
    emp_test_run_window(CHAIN_TIME);
    emp_check(SDL_GetTicks() - start_time < STEP_TIME_MAX / 2, "an endless chain of messages does not stop emp_quit");
    emp_check(chain->handled > 10U, "the chain runs");
    emp_check(frames >= 3U, "the window draws while the chain runs");
    lv_timer_delete(timer);
    (void)lv_display_remove_event_cb_with_user_data(display, count_frame, &frames);
}

static emp_window_t *open_window(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage message test", .width = 320, .height = 240},
                              &window) == EMP_OK,
              "a window opens");
    return window;
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    chain_t chain = {0};
    emp_test_start_window_app();
    emp_window_t *window = open_window();
    check_wake();
    check_live_size();
    check_chain(window, &chain);
    emp_check(emp_post(close_window, window) == EMP_OK, "the message is accepted");
    push_live_size();
    emp_check(emp_window_screen(window) == NULL && emp_test_system_window() != NULL,
              "the window closes only when SDL3 does not use it");
    emp_check(emp_run() == EMP_OK && emp_test_system_window() == NULL, "a closed window ends emp_run");
    emp_check(emp_stop() == EMP_OK, "an endless chain of messages does not stop emp_stop");
    emp_check(chain.last_result == EMP_ERROR_NOT_STARTED, "the chain ends in emp_stop");

    emp_test_start_window_app();
    (void)open_window();
    check_quit();
    return emp_check_exit_code();
}
