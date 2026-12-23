/* A public function that changes the UI refuses a call from a different thread. In a debug build it is an assertion. */

#include <emp_internal/assert.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stddef.h>
#include <stdio.h>

/* The arguments of the calls are correct, thus only the thread is wrong. */
static emp_window_t *window;
static lv_obj_t *widget;
static const emp_style_t style = {.name = "test"};

static unsigned int assertion_count;

static void count_assertion(const char *message)
{
    (void)message;
    assertion_count++;
}

static emp_result_t open_window(void)
{
    emp_window_t *other_window = NULL;
    return emp_window_open(NULL, &other_window);
}

static emp_result_t close_window(void)
{
    return emp_window_close(window);
}

static emp_result_t set_window_size(void)
{
    return emp_window_set_size(window, 300, 200);
}

static emp_result_t set_window_title(void)
{
    return emp_window_set_title(window, "title");
}

static emp_result_t read_window_screen(void)
{
    return emp_window_screen(window) == NULL ? EMP_ERROR_WRONG_THREAD : EMP_OK; /* It has no other error value. */
}

static emp_result_t read_focus_group(void)
{
    return emp_window_focus_group(window) == NULL ? EMP_ERROR_WRONG_THREAD : EMP_OK; /* It has no other error value. */
}

static emp_result_t read_renderer_info(void)
{
    emp_renderer_info_t info;
    return emp_renderer_info(&info);
}

static emp_result_t write_clipboard(void)
{
    return emp_clipboard_set_text("text");
}

static emp_result_t read_clipboard(void)
{
    return emp_clipboard_text(NULL, 0, NULL);
}

static emp_result_t apply_style(void)
{
    return emp_style_apply(widget, &style);
}

static emp_result_t apply_style_to_part(void)
{
    return emp_style_apply_part(widget, LV_PART_MAIN, &style);
}

static emp_result_t remove_style(void)
{
    return emp_style_remove(widget, &style);
}

static emp_result_t resolve_color(void)
{
    lv_color32_t value;
    return emp_color_resolve((emp_color_t)EMP_WHITE, &value);
}

static emp_result_t add_font(void)
{
    return emp_font_add(&(emp_font_desc_t){.family = "Test", .path = "missing.ttf"});
}

static emp_result_t set_theme(void)
{
    return emp_theme_set(&emp_theme_light);
}

static emp_result_t join_focus(void)
{
    return emp_focus_join(widget);
}

typedef struct call {
    const char *name;
    emp_result_t (*function)(void);
} call_t;

/* A new public function that calls emp_check_ui_call needs a line here. */
static const call_t calls[] = {
    {"emp_window_open", open_window},
    {"emp_window_close", close_window},
    {"emp_window_set_size", set_window_size},
    {"emp_window_set_title", set_window_title},
    {"emp_window_screen", read_window_screen},
    {"emp_window_focus_group", read_focus_group},
    {"emp_renderer_info", read_renderer_info},
    {"emp_clipboard_set_text", write_clipboard},
    {"emp_clipboard_text", read_clipboard},
    {"emp_run", emp_run},
    {"emp_quit", emp_quit},
    {"emp_stop", emp_stop},
    {"emp_style_apply", apply_style},
    {"emp_style_apply_part", apply_style_to_part},
    {"emp_style_remove", remove_style},
    {"emp_color_resolve", resolve_color},
    {"emp_font_add", add_font},
    {"emp_theme_set", set_theme},
    {"emp_focus_join", join_focus},
};

enum { CALL_COUNT = sizeof(calls) / sizeof(calls[0]) };

static int SDLCALL run_call(void *data)
{
    const call_t *call = data;
    return (int)call->function();
}

static void check_call(const call_t *call)
{
#ifdef NDEBUG
    const unsigned int expected_count = 0;
#else
    const unsigned int expected_count = 1;
#endif
    char description[128];
    (void)snprintf(description, sizeof(description), "%s on a different thread is an error", call->name);
    assertion_count = 0;
    int result = -1;
    SDL_Thread *thread = SDL_CreateThread(run_call, "wrong", (void *)(uintptr_t)call);
    emp_check(thread != NULL, "the thread starts");
    SDL_WaitThread(thread, &result);
    emp_check(result == (int)EMP_ERROR_WRONG_THREAD, description);
    (void)snprintf(description, sizeof(description), "%s causes %u assertions", call->name, expected_count);
    emp_check(assertion_count == expected_count, description);
}

int main(void)
{
    emp_assert_set(count_assertion);
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a window opens");
    widget = lv_label_create(emp_test_screen());
    emp_check(emp_style_apply(widget, &style) == EMP_OK, "the UI thread can call the functions");
    emp_check(assertion_count == 0U, "a correct call causes no assertion");
    for (size_t i = 0; i < CALL_COUNT; i++) {
        check_call(&calls[i]);
    }
    emp_check(emp_window_close(window) == EMP_OK, "the wrong calls changed nothing");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_assert_set(NULL);
    return emp_check_exit_code();
}
