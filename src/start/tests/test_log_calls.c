/* The log function of an app runs also while Empennage starts and stops. The functions that it calls then return an error. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL_hints.h>

#include <stdbool.h>
#include <stddef.h>

static unsigned int message_count;
static bool calls_now; /* The log function calls Empennage. It must not do this again for the messages of these calls. */

/* A useful log function can copy the message to the clipboard. The other calls are not useful, but they must not crash. */
static void call_functions(emp_log_level_t level, const char *message, void *user_data)
{
    (void)level;
    (void)user_data;
    if (calls_now) {
        return;
    }
    calls_now = true;
    message_count++;
    char text[16];
    size_t length = 0;
    emp_renderer_info_t info;
    emp_window_t *window = NULL;
    lv_color32_t color;
    emp_check(emp_clipboard_set_text(message) == EMP_ERROR_NOT_STARTED, "the log function cannot write the clipboard");
    emp_check(emp_clipboard_text(text, sizeof(text), &length) == EMP_ERROR_NOT_STARTED,
              "the log function cannot read the clipboard");
    emp_check(emp_renderer_info(&info) == EMP_ERROR_NOT_STARTED, "the renderer is not ready");
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_NOT_STARTED, "the log function cannot open a window");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_ERROR_NOT_STARTED, "the log function cannot change the theme");
    emp_check(emp_font_add(&(emp_font_desc_t){.family = "Test", .path = "missing.ttf"}) == EMP_ERROR_NOT_STARTED,
              "the log function cannot add a font");
    emp_check(emp_color_resolve((emp_color_t)EMP_WHITE, &color) == EMP_ERROR_NOT_STARTED, "the theme has no values");
    emp_check(emp_run() == EMP_ERROR_NOT_STARTED && emp_quit() == EMP_ERROR_NOT_STARTED, "the event loop cannot run");
    emp_check(emp_stop() == EMP_ERROR_NOT_STARTED, "the log function cannot stop a start");
    calls_now = false;
}

/* SDL3 does not start, thus the core module runs and the platform module does not. */
static void check_failed_start(void)
{
    emp_check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "does_not_exist", SDL_HINT_OVERRIDE),
              "SDL3 accepts the hint");
    message_count = 0;
    emp_check(emp_start(NULL) == EMP_ERROR_SYSTEM && message_count > 0U, "the start fails and writes to the log");
    emp_check(!lv_is_initialized(), "nothing runs after the error");
    (void)SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

/* A usual start also writes messages, for example the reason why Vulkan is not available. */
static void check_start(void)
{
    emp_check(emp_start(NULL) == EMP_OK, "the start works");
    emp_log_set(NULL, NULL);
    emp_check(emp_clipboard_set_text("text") == EMP_OK, "the clipboard works after the start");
    emp_log_set(call_functions, NULL);
    emp_check(emp_stop() == EMP_OK, "the stop works");
}

int main(void)
{
    emp_log_set(call_functions, NULL);
    check_failed_start();
    check_start();
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
