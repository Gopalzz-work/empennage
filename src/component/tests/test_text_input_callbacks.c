/* What the callbacks of a text input can do, its focus, and the work of an idle app with a cursor. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct app {
    unsigned int calls;
    emp_window_t *window;
} app_t;

typedef void (*callback_t)(lv_obj_t *input, const char *text, void *user_data);

/* --- The user --- */

/* Each action calls on_change or on_submit one time. The content is "abc", and it is selected. */
typedef enum action {
    TYPE,
    ERASE,
    CUT,
    PASTE,
    SUBMIT,
    ACTION_COUNT
} action_t;

static const char *const results[ACTION_COUNT] = {
    [TYPE] = "x", [ERASE] = "", [CUT] = "", [PASTE] = "pasted", [SUBMIT] = "abc",
};

static emp_result_t act(action_t action)
{
    emp_result_t result = emp_clipboard_set_text("pasted");
    result = result == EMP_OK ? emp_test_key(EMP_KEY_SELECT_ALL, EMP_MODIFIER_CONTROL) : result;
    if (result == EMP_OK) {
        switch (action) {
        case TYPE:
            result = emp_test_text("x");
            break;
        case ERASE:
            result = emp_test_key(LV_KEY_BACKSPACE, 0);
            break;
        case CUT:
            result = emp_test_key(EMP_KEY_CUT, EMP_MODIFIER_CONTROL);
            break;
        case PASTE:
            result = emp_test_key(EMP_KEY_PASTE, EMP_MODIFIER_CONTROL);
            break;
        default:
            result = emp_test_key(LV_KEY_ENTER, 0);
            break;
        }
    }
    return result;
}

static lv_obj_t *add_input(lv_obj_t *parent, callback_t callback, app_t *app)
{
    lv_obj_t *input = emp_text_input_create(parent, &(emp_text_input_desc_t){
                                                        .text = "abc",
                                                        .accessible_name = "Text",
                                                        .on_change = callback,
                                                        .on_submit = callback,
                                                        .user_data = app,
                                                    });
    emp_check(input != NULL && emp_test_run(0) == EMP_OK && emp_test_click(input) == EMP_OK,
              "the user clicks a new text input");
    return input;
}

/* --- Delete --- */

/* The address sanitizer finds a text that the component released too early. */
static size_t read_text(const char *text)
{
    return strlen(text);
}

static void delete_input(lv_obj_t *input, const char *text, void *user_data)
{
    app_t *app = user_data;
    const size_t length = read_text(text);
    lv_obj_delete(input);
    app->calls += read_text(text) == length ? 1U : 0U;
}

static void delete_parent(lv_obj_t *input, const char *text, void *user_data)
{
    app_t *app = user_data;
    const size_t length = read_text(text);
    lv_obj_delete(lv_obj_get_parent(input));
    app->calls += read_text(text) == length ? 1U : 0U;
}

static void close_window(lv_obj_t *input, const char *text, void *user_data)
{
    (void)input;
    app_t *app = user_data;
    const size_t length = read_text(text);
    emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
    app->calls += read_text(text) == length ? 1U : 0U;
}

static void check_delete(action_t action)
{
    app_t app = {0};
    (void)add_input(emp_test_screen(), delete_input, &app);
    emp_check(act(action) == EMP_OK && emp_test_run(1000) == EMP_OK && app.calls == 1U &&
                  lv_obj_get_child_count(emp_test_screen()) == 0U,
              "the callback can delete the text input");

    app.calls = 0;
    (void)add_input(lv_obj_create(emp_test_screen()), delete_parent, &app);
    emp_check(act(action) == EMP_OK && emp_test_run(1000) == EMP_OK && app.calls == 1U &&
                  lv_obj_get_child_count(emp_test_screen()) == 0U,
              "the callback can delete the parent of the text input");

    app.calls = 0;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &app.window) == EMP_OK &&
                  emp_test_select_window(app.window) == EMP_OK,
              "a second window opens");
    (void)add_input(emp_test_screen(), close_window, &app);
    (void)act(action); /* The release of the key comes after the end of the window, thus it can be an error. */
    emp_check(app.calls == 1U && emp_window_screen(app.window) == NULL, "the callback can close the window");
    emp_check(emp_test_select_window(NULL) == EMP_OK && emp_test_run(1000) == EMP_OK,
              "the test uses the first window again");
}

/* The stop starts after the callback, thus the callback can still read the text and the text input. */
static void stop_app(lv_obj_t *input, const char *text, void *user_data)
{
    app_t *app = user_data;
    const size_t length = read_text(text);
    emp_check(emp_stop() == EMP_OK, "the callback stops the app");
    app->calls += read_text(text) == length && strcmp(emp_text_input_text(input), text) == 0 ? 1U : 0U;
}

static void check_stop(action_t action)
{
    app_t app = {0};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    (void)add_input(emp_test_screen(), stop_app, &app);
    (void)act(action); /* The release of the key comes after the end of the app, thus it is an error. */
    emp_check(app.calls == 1U && emp_test_run(0) == EMP_ERROR_NOT_STARTED &&
                  emp_test_stop() == EMP_ERROR_NOT_STARTED,
              "the callback can stop the app");
}

/* --- Change --- */

/* Sets a longer text two times, then a part of the text of the callback. */
static void change_text(lv_obj_t *input, const char *text, void *user_data)
{
    app_t *app = user_data;
    app->calls++;
    char large[2000];
    (void)memset(large, 'm', sizeof(large) - 1U);
    large[sizeof(large) - 1U] = '\0';
    const size_t length = read_text(text);
    emp_check(emp_text_input_set_text(input, large) == EMP_OK && emp_text_input_set_text(input, "short") == EMP_OK &&
                  read_text(text) == length,
              "the text of the callback stays valid after a change");
    emp_check(emp_text_input_set_text(input, text) == EMP_OK && strcmp(emp_text_input_text(input), text) == 0,
              "the callback can set its own text");
}

static void check_change(action_t action)
{
    app_t app = {0};
    lv_obj_t *input = add_input(emp_test_screen(), change_text, &app);
    emp_check(act(action) == EMP_OK && emp_test_run(1000) == EMP_OK && app.calls == 1U &&
                  strcmp(emp_text_input_text(input), results[action]) == 0,
              "a callback that sets the text runs one time");
    lv_obj_delete(input);
}

static void make_upper_case(lv_obj_t *input, const char *text, void *user_data)
{
    app_t *app = user_data;
    app->calls++;
    char upper[16] = {0};
    for (size_t i = 0; i < sizeof(upper) - 1U && text[i] != '\0'; i++) {
        upper[i] = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 'a' + 'A') : text[i];
    }
    emp_check(emp_text_input_set_text(input, upper) == EMP_OK, "the callback changes the letters");
}

static void check_filter(void)
{
    app_t app = {0};
    lv_obj_t *input = add_input(emp_test_screen(), make_upper_case, &app);
    emp_check(emp_test_key(LV_KEY_HOME, 0) == EMP_OK && emp_test_text("xy") == EMP_OK && app.calls == 2U &&
                  strcmp(emp_text_input_text(input), "XYABC") == 0,
              "the cursor keeps its place when the callback changes the letters");
    emp_check(emp_test_key(LV_KEY_END, 0) == EMP_OK && emp_test_text("z") == EMP_OK && emp_test_text("z") == EMP_OK &&
                  strcmp(emp_text_input_text(input), "XYABCZZ") == 0,
              "a cursor at the end stays at the end");
    lv_obj_delete(input);
}

/* --- Focus --- */

static bool shows_ring(const lv_obj_t *widget)
{
    emp_check(emp_test_run(1000) == EMP_OK, "the app shows the focus");
    return lv_obj_get_style_outline_width(widget, LV_PART_MAIN) == 2;
}

static void check_focus(void)
{
    app_t app = {0};
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Before"});
    lv_obj_set_pos(button, 0, 100);
    lv_obj_t *input = add_input(emp_test_screen(), NULL, &app);
    emp_check(shows_ring(input), "a click on a text input shows the ring");
    emp_check(emp_test_click(button) == EMP_OK && !shows_ring(input), "the ring goes away with the focus");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && shows_ring(input) && emp_test_text("d") == EMP_OK &&
                  strcmp(emp_text_input_text(input), "abcd") == 0,
              "Tab moves the focus to the text input, and the cursor is at the end");
    lv_obj_clean(emp_test_screen());
}

/* --- Idle --- */

static uint32_t frames_in(uint32_t milliseconds)
{
    const uint32_t before = emp_test_frame_count();
    emp_check(emp_test_run(milliseconds) == EMP_OK, "the app is idle");
    return emp_test_frame_count() - before;
}

static void check_idle(void)
{
    app_t app = {0};
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Other"});
    lv_obj_set_pos(button, 0, 100);
    lv_obj_t *input = add_input(emp_test_screen(), NULL, &app);
    emp_check(frames_in(1000) > 0U, "the focus ring appears");
    const uint64_t allocations = emp_test_own_allocation_count();
    const uint32_t blinks = frames_in(10000);
    emp_check(blinks >= 18U && blinks <= 21U, "in 10 seconds, the cursor changes 20 times and causes no other frame");
    emp_check(emp_test_own_allocation_count() == allocations, "the cursor allocates no memory");
    emp_check(emp_test_key(EMP_KEY_SELECT_ALL, 0) == EMP_OK && frames_in(100) > 0U && frames_in(10000) == 0U,
              "a selection has no cursor and no frames");
    emp_check(emp_test_key(LV_KEY_END, 0) == EMP_OK && frames_in(100) > 0U, "the cursor is visible again");
    lv_obj_set_state(input, LV_STATE_DISABLED, true);
    emp_check(frames_in(1000) > 0U && frames_in(10000) == 0U, "a disabled text input has no cursor and no frames");
    lv_obj_set_state(input, LV_STATE_DISABLED, false);
    emp_check(emp_test_click(button) == EMP_OK && frames_in(1000) > 0U && frames_in(10000) == 0U,
              "without the focus, there is no cursor and there are no frames");
    lv_obj_clean(emp_test_screen());
}

/* LVGL gives the focus of a hidden widget to the next one, and the platform module takes it away. */
static void check_hidden(void)
{
    app_t app = {0};
    lv_obj_t *next = emp_text_input_create(emp_test_screen(), &(emp_text_input_desc_t){.accessible_name = "Next"});
    lv_obj_set_pos(next, 0, 100);
    emp_check(emp_test_text("a") == EMP_OK && strcmp(emp_text_input_text(next), "") == 0 && !shows_ring(next),
              "a new text input has no focus");
    lv_obj_t *input = add_input(emp_test_screen(), NULL, &app);
    lv_obj_set_hidden(input, true);
    emp_check(emp_test_text("a") == EMP_OK && strcmp(emp_text_input_text(next), "") == 0 && !shows_ring(next) &&
                  frames_in(10000) == 0U,
              "after the text input is hidden, the next one has no focus and no cursor");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_text("a") == EMP_OK && shows_ring(next) &&
                  strcmp(emp_text_input_text(next), "a") == 0 && strcmp(emp_text_input_text(input), "abc") == 0,
              "Tab gives the focus to the next text input");
    lv_obj_clean(emp_test_screen());
}

static void check_steady_typing(void)
{
    app_t app = {0};
    lv_obj_t *input = add_input(emp_test_screen(), NULL, &app);
    emp_check(emp_test_text("defgh") == EMP_OK && emp_test_run(1000) == EMP_OK, "the first frames load the glyphs");
    const uint64_t before = emp_test_own_allocation_count();
    for (int i = 0; i < 10; i++) {
        emp_check(emp_test_key(LV_KEY_BACKSPACE, 0) == EMP_OK && emp_test_run(20) == EMP_OK &&
                      emp_test_text("h") == EMP_OK && emp_test_run(20) == EMP_OK,
                  "the user types");
    }
    emp_check(emp_test_own_allocation_count() == before, "a short text allocates no memory for each character");
    lv_obj_delete(input);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    for (int action = 0; action < ACTION_COUNT; action++) {
        check_delete((action_t)action);
        check_change((action_t)action);
    }
    check_filter();
    check_focus();
    check_idle();
    check_hidden();
    check_steady_typing();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    for (int action = 0; action < ACTION_COUNT; action++) {
        check_stop((action_t)action);
    }
    return emp_check_exit_code();
}
