/* A public function that changes the UI refuses a call from a different thread. In a debug build it is an assertion. */

#include <emp_internal/assert.h>
#include <emp_internal/input.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stddef.h>
#include <stdio.h>

/* The arguments of the calls are correct, thus only the thread is wrong. */
static emp_window_t *window;
static lv_obj_t *widget;
static const lv_display_t *display;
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

static emp_result_t set_window_position(void)
{
    return emp_window_set_position(window, 10, 10);
}

static emp_result_t read_window_position(void)
{
    int32_t x = 0;
    int32_t y = 0;
    return emp_window_position(window, &x, &y);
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

static emp_result_t read_theme(void)
{
    return emp_theme_tokens() == NULL ? EMP_ERROR_WRONG_THREAD : EMP_OK; /* It has no other error value. */
}

static emp_result_t set_motion(void)
{
    return emp_motion_set(EMP_MOTION_FULL);
}

static emp_result_t read_scale(void)
{
    return emp_display_scale(display) == 1.0f ? EMP_ERROR_WRONG_THREAD : EMP_OK;
}

static emp_result_t read_modifiers(void)
{
    return emp_key_modifiers() == 0U ? EMP_ERROR_WRONG_THREAD : EMP_OK;
}

static emp_result_t read_repeated(void)
{
    return !emp_key_is_repeated() ? EMP_ERROR_WRONG_THREAD : EMP_OK;
}

static emp_result_t join_focus(void)
{
    return emp_focus_join(widget);
}

static emp_result_t set_accessibility(void)
{
    return emp_accessibility_set(widget, EMP_ROLE_BUTTON, "name");
}

static emp_result_t read_role(void)
{
    return emp_accessibility_role(widget) == EMP_ROLE_NONE ? EMP_ERROR_WRONG_THREAD : EMP_OK;
}

static emp_result_t read_name(void)
{
    return emp_accessibility_name(widget)[0] == '\0' ? EMP_ERROR_WRONG_THREAD : EMP_OK;
}

/* The create functions of all components have the same check. */
static emp_result_t create_component(void)
{
    return emp_label_create(widget, NULL) == NULL ? EMP_ERROR_WRONG_THREAD : EMP_OK;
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
    {"emp_window_set_position", set_window_position},
    {"emp_window_position", read_window_position},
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
    {"emp_theme_tokens", read_theme},
    {"emp_motion_set", set_motion},
    {"emp_display_scale", read_scale},
    {"emp_key_modifiers", read_modifiers},
    {"emp_key_is_repeated", read_repeated},
    {"emp_focus_join", join_focus},
    {"emp_accessibility_set", set_accessibility},
    {"emp_accessibility_role", read_role},
    {"emp_accessibility_name", read_name},
    {"emp_label_create", create_component},
    {"emp_last_error", emp_last_error},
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

static bool was_checked;

static void check_calls(lv_event_t *event)
{
    (void)event;
    if (!emp_key_is_repeated()) {
        return;
    }
    for (size_t i = 0; i < CALL_COUNT; i++) {
        check_call(&calls[i]);
    }
    was_checked = true;
}

/* The user holds Shift and an arrow key. */
static emp_result_t hold_key(void)
{
    emp_input_t input = {.kind = EMP_INPUT_KEY, .key = LV_KEY_RIGHT, .modifiers = EMP_MODIFIER_SHIFT, .pressed = true};
    const emp_result_t result = emp_window_input(window, &input);
    input.repeated = true;
    return result == EMP_OK ? emp_window_input(window, &input) : result;
}

int main(void)
{
    emp_assert_set(count_assertion);
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a window opens");
    widget = lv_label_create(emp_window_screen(window));
    emp_check(emp_style_apply(widget, &style) == EMP_OK, "the UI thread can call the functions");
    emp_check(assertion_count == 0U, "a correct call causes no assertion");
    emp_check(emp_window_input(window, &(emp_input_t){.kind = EMP_INPUT_SCALE, .scale = 2.0f}) == EMP_OK,
              "the window has a display scale");
    display = lv_obj_get_display(widget);
    emp_check(emp_accessibility_set(widget, EMP_ROLE_TEXT, "text") == EMP_OK, "the widget has a role and a name");
    emp_check(lv_obj_add_event_cb(widget, check_calls, LV_EVENT_KEY, NULL) != NULL, "the widget gets keys");
    emp_check(emp_focus_join(widget) == EMP_OK, "the widget can have the focus");
    lv_group_focus_obj(widget);
    /* The functions for keys have a value only during an input event. The second key is a repeated one. */
    emp_check(hold_key() == EMP_OK && was_checked, "the calls run during a key event");
    emp_check(emp_last_error() == EMP_OK, "a call on a different thread does not change the last error");
    emp_check(emp_window_close(window) == EMP_OK, "the wrong calls changed nothing");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_assert_set(NULL);
    return emp_check_exit_code();
}
