/* The user types, selects, copies and pastes. The test reads the result with emp_text_input_text and the clipboard. */

#include <emp_internal/input.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>
#include <string.h>

typedef struct app {
    unsigned int changes;
    unsigned int submits;
    char text[64]; /* the text of the last callback */
} app_t;

static void keep_text(app_t *app, const char *text)
{
    const size_t length = strlen(text);
    if (length < sizeof(app->text)) {
        (void)memcpy(app->text, text, length + 1U);
    }
}

static void on_change(lv_obj_t *input, const char *text, void *user_data)
{
    app_t *app = user_data;
    app->changes++;
    keep_text(app, text);
    emp_check(strcmp(text, emp_text_input_text(input)) == 0, "the callback gets the new text");
}

static void on_submit(lv_obj_t *input, const char *text, void *user_data)
{
    (void)input;
    app_t *app = user_data;
    app->submits++;
    keep_text(app, text);
}

/* --- The user --- */

/* Makes the text input with the focus and with the cursor at the end of the text. */
static lv_obj_t *open_input(const emp_text_input_desc_t *desc, app_t *app)
{
    emp_text_input_desc_t used = *desc;
    used.accessible_name = "Text";
    used.on_change = on_change;
    used.on_submit = on_submit;
    used.user_data = app;
    lv_obj_t *input = emp_text_input_create(emp_test_screen(), &used);
    emp_check(input != NULL, "the app creates a text input");
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(input) == EMP_OK && emp_test_key(LV_KEY_END, 0) == EMP_OK,
              "the user clicks the text input");
    return input;
}

static void press(uint32_t key, uint32_t modifiers, unsigned int times)
{
    for (unsigned int i = 0; i < times; i++) {
        emp_check(emp_test_key(key, modifiers) == EMP_OK, "the user presses a key");
    }
}

static void type(const char *text)
{
    emp_check(emp_test_text(text) == EMP_OK, "the user types");
}

static void set_clipboard(const char *text)
{
    emp_check(emp_clipboard_set_text(text) == EMP_OK, "a different program copies a text");
}

static bool has_text(const lv_obj_t *input, const char *text)
{
    return strcmp(emp_text_input_text(input), text) == 0;
}

static bool clipboard_has(const char *text)
{
    char buffer[128];
    return emp_clipboard_text(buffer, sizeof(buffer), NULL) == EMP_OK && strcmp(buffer, text) == 0;
}

/* --- Keyboard --- */

static void check_typing(void)
{
    app_t app = {0};
    lv_obj_t *input = open_input(&(emp_text_input_desc_t){.text = "ab"}, &app);
    type("c d\xC3\xBC\xE2\x82\xAC");
    emp_check(has_text(input, "abc d\xC3\xBC\xE2\x82\xAC") && app.changes == 5U && strcmp(app.text, emp_text_input_text(input)) == 0,
              "each character is one change, and Space is a character");
    press(LV_KEY_LEFT, 0, 1);
    press(LV_KEY_BACKSPACE, 0, 1);
    emp_check(has_text(input, "abc d\xE2\x82\xAC"), "Backspace removes the full character before the cursor");
    press(LV_KEY_DEL, 0, 1);
    emp_check(has_text(input, "abc d"), "Delete removes the full character behind the cursor");
    app.changes = 0;
    press(LV_KEY_DEL, 0, 1);
    press(LV_KEY_HOME, 0, 1);
    press(LV_KEY_BACKSPACE, 0, 1);
    press(LV_KEY_LEFT, 0, 1);
    press(LV_KEY_UP, 0, 1);
    press(LV_KEY_DOWN, 0, 1);
    press(EMP_KEY_PAGE_UP, 0, 1);
    press(EMP_KEY_F1, 0, 1);
    press(LV_KEY_ESC, 0, 1);
    emp_check(has_text(input, "abc d") && app.changes == 0U, "keys without an effect do not call the app");
    type("x");
    emp_check(has_text(input, "xabc d"), "Home moves the cursor to the start");
    emp_check(emp_test_hold_text(" ", 3) == EMP_OK && has_text(input, "x    abc d"), "a held Space key makes more spaces");
    press(LV_KEY_ENTER, 0, 1);
    emp_check(app.submits == 1U && strcmp(app.text, "x    abc d") == 0 && has_text(input, "x    abc d"),
              "Enter sends the text and does not change it");
    lv_obj_delete(input);
}

static void check_key_selection(void)
{
    const uint32_t shift = EMP_MODIFIER_SHIFT;
    app_t app = {0};
    lv_obj_t *input = open_input(&(emp_text_input_desc_t){.text = "a\xC3\xBC" "bcd"}, &app);
    press(LV_KEY_LEFT, 0, 1);
    press(LV_KEY_LEFT, shift, 3);
    press(EMP_KEY_COPY, EMP_MODIFIER_CONTROL, 1);
    emp_check(clipboard_has("\xC3\xBC" "bc"), "Shift and the left arrow select full characters");
    press(LV_KEY_RIGHT, shift, 1);
    press(EMP_KEY_COPY, EMP_MODIFIER_CONTROL, 1);
    emp_check(clipboard_has("bc"), "Shift and the right arrow make the selection smaller");
    press(LV_KEY_LEFT, 0, 1);
    type("1");
    emp_check(has_text(input, "a\xC3\xBC" "1bcd"), "the left arrow goes to the start of the selection");
    press(LV_KEY_RIGHT, shift, 2);
    press(LV_KEY_RIGHT, 0, 1);
    type("2");
    emp_check(has_text(input, "a\xC3\xBC" "1bc2d"), "the right arrow goes to the end of the selection");
    press(LV_KEY_HOME, shift, 1);
    type("x");
    emp_check(has_text(input, "xd"), "a character replaces the selection from Shift and Home");
    press(LV_KEY_END, shift, 1);
    press(LV_KEY_BACKSPACE, 0, 1);
    emp_check(has_text(input, "x"), "Backspace removes the selection from Shift and End");
    press(EMP_KEY_SELECT_ALL, EMP_MODIFIER_CONTROL, 1);
    press(LV_KEY_DEL, 0, 1);
    emp_check(has_text(input, ""), "Delete removes the selection of the full text");
    lv_obj_delete(input);
}

/* The testkit has no function that holds Enter, thus the test sends the events of the window system. */
static void check_held_enter(void)
{
    app_t app = {0};
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &window) == EMP_OK &&
                  emp_test_select_window(window) == EMP_OK,
              "a second window opens");
    (void)open_input(&(emp_text_input_desc_t){.text = "ab"}, &app);
    emp_input_t input = {.kind = EMP_INPUT_KEY, .key = LV_KEY_ENTER, .pressed = true};
    emp_check(emp_window_input(window, &input) == EMP_OK, "the user presses Enter");
    input.repeated = true;
    for (int i = 0; i < 3; i++) {
        emp_check(emp_window_input(window, &input) == EMP_OK, "the user holds Enter");
    }
    input = (emp_input_t){.kind = EMP_INPUT_KEY, .key = LV_KEY_ENTER};
    emp_check(emp_window_input(window, &input) == EMP_OK && app.submits == 1U, "a held Enter key sends the text one time");
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the second window closes");
}

/* --- Clipboard --- */

static void check_clipboard(void)
{
    const uint32_t control = EMP_MODIFIER_CONTROL;
    app_t app = {0};
    lv_obj_t *input = open_input(&(emp_text_input_desc_t){.text = "one two"}, &app);
    set_clipboard("old");
    press(EMP_KEY_COPY, control, 1);
    press(EMP_KEY_CUT, control, 1);
    emp_check(clipboard_has("old") && has_text(input, "one two") && app.changes == 0U,
              "without a selection, copy and cut do nothing");
    press(EMP_KEY_SELECT_ALL, control, 1);
    press(EMP_KEY_COPY, control, 1);
    emp_check(clipboard_has("one two") && has_text(input, "one two") && app.changes == 0U, "copy keeps the text");
    press(EMP_KEY_CUT, control, 1);
    emp_check(clipboard_has("one two") && has_text(input, "") && app.changes == 1U, "cut removes the text");
    press(EMP_KEY_PASTE, control, 2);
    emp_check(has_text(input, "one twoone two") && app.changes == 3U, "paste inserts the text at the cursor");

    set_clipboard("a\tb\r\nc\n");
    press(EMP_KEY_SELECT_ALL, control, 1);
    press(EMP_KEY_PASTE, control, 1);
    emp_check(has_text(input, "a b c"), "paste replaces the selection and makes one line");
    set_clipboard("");
    press(EMP_KEY_SELECT_ALL, control, 1);
    press(EMP_KEY_PASTE, control, 1);
    emp_check(has_text(input, "a b c") && app.changes == 4U, "an empty clipboard keeps the selection");
    lv_obj_delete(input);
}

static void check_max_length(void)
{
    app_t app = {0};
    lv_obj_t *input = open_input(&(emp_text_input_desc_t){.text = "ab", .max_length = 5}, &app);
    set_clipboard("\xC3\xA4\xC3\xB6\n\xC3\xBC!");
    press(EMP_KEY_PASTE, 0, 1);
    emp_check(has_text(input, "ab\xC3\xA4\xC3\xB6 "), "a paste keeps the characters that fit");
    app.changes = 0;
    type("x");
    press(EMP_KEY_PASTE, 0, 1);
    emp_check(has_text(input, "ab\xC3\xA4\xC3\xB6 ") && app.changes == 0U, "a full text input accepts no character");
    press(LV_KEY_LEFT, EMP_MODIFIER_SHIFT, 2);
    press(EMP_KEY_PASTE, 0, 1);
    emp_check(has_text(input, "ab\xC3\xA4\xC3\xA4\xC3\xB6"), "a paste can use the place of the selection");
    lv_obj_delete(input);
}

static void check_read_only(void)
{
    app_t app = {0};
    lv_obj_t *input = open_input(&(emp_text_input_desc_t){.text = "fixed", .read_only = true}, &app);
    press(LV_KEY_LEFT, EMP_MODIFIER_SHIFT, 2);
    press(EMP_KEY_COPY, EMP_MODIFIER_CONTROL, 1);
    emp_check(clipboard_has("ed"), "the user can copy from a read-only text input");
    press(EMP_KEY_CUT, EMP_MODIFIER_CONTROL, 1);
    press(EMP_KEY_PASTE, EMP_MODIFIER_CONTROL, 1);
    press(LV_KEY_BACKSPACE, 0, 1);
    press(LV_KEY_DEL, 0, 1);
    type("x");
    emp_check(has_text(input, "fixed") && app.changes == 0U, "the user cannot change the text");
    emp_check(emp_text_input_set_text(input, "new") == EMP_OK && has_text(input, "new") && app.changes == 0U,
              "the app can change the text, and this does not call on_change");
    lv_obj_set_state(input, LV_STATE_DISABLED, true);
    press(LV_KEY_ENTER, 0, 1);
    emp_check(app.submits == 0U, "a disabled text input ignores the keys");
    lv_obj_delete(input);
}

/* --- Mouse --- */

/* The left edge of the character with this number of characters before it, on the display. LVGL measures the text. */
static float edge_of(const lv_obj_t *input, const char *before)
{
    lv_area_t area;
    lv_point_t size;
    lv_obj_get_content_coords(input, &area);
    lv_text_get_size(&size, before, lv_obj_get_style_text_font(input, LV_PART_MAIN), 0, 0, LV_COORD_MAX,
                     LV_TEXT_FLAG_EXPAND);
    return (float)(area.x1 + size.x);
}

static void drag(float from, float to)
{
    emp_check(emp_test_mouse_move(from, 18) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_move((from + to) / 2, 18) == EMP_OK && emp_test_mouse_move(to, 100) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK,
              "the user drags the mouse");
}

static void check_mouse(void)
{
    app_t app = {0};
    lv_obj_t *input = open_input(&(emp_text_input_desc_t){.text = "Hamburg"}, &app);
    drag(edge_of(input, "Ha"), edge_of(input, "Hambu"));
    press(EMP_KEY_COPY, 0, 1);
    emp_check(clipboard_has("mbu"), "a drag to the right selects");
    drag(edge_of(input, "Hambu"), edge_of(input, "H"));
    press(EMP_KEY_COPY, 0, 1);
    emp_check(clipboard_has("ambu"), "a drag to the left selects");
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK, "the mouse moves without a button");
    press(EMP_KEY_COPY, 0, 1);
    emp_check(clipboard_has("ambu"), "the selection stays after the release");
    drag(edge_of(input, "Hambur") + 1, 315);
    press(EMP_KEY_COPY, 0, 1);
    emp_check(clipboard_has("g"), "a drag can end behind the text");
    drag(edge_of(input, "Ham") + 1, edge_of(input, "Ham") + 1);
    type("-");
    emp_check(has_text(input, "Ham-burg"), "a click moves the cursor to the nearest character edge");
    lv_obj_delete(input);
}

/* The start of a long text is hidden while the cursor is at its end. */
static void check_long_text(void)
{
    static const emp_style_t narrow = {.w = 20};
    app_t app = {0};
    lv_obj_t *input = open_input(&(emp_text_input_desc_t){.text = "0123456789abcdefghij", .style = &narrow}, &app);
    emp_check(emp_test_run(0) == EMP_OK, "the text input scrolls to the cursor");
    drag(60, 2);
    press(EMP_KEY_COPY, 0, 1);
    char part[64] = {0};
    size_t length = 0;
    emp_check(emp_clipboard_text(part, sizeof(part), &length) == EMP_OK && length > 1U && length < 10U &&
                  strstr("abcdefghij", part) != NULL,
              "the mouse selects the characters that the user sees");
    press(LV_KEY_HOME, 0, 1);
    emp_check(emp_test_run(0) == EMP_OK, "the text input scrolls to the start");
    drag(edge_of(input, "0") + 1, edge_of(input, "012") + 1);
    press(EMP_KEY_COPY, 0, 1);
    emp_check(clipboard_has("12"), "Home shows the start of the text again");
    lv_obj_delete(input);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_typing();
    check_key_selection();
    check_held_enter();
    check_clipboard();
    check_max_length();
    check_read_only();
    check_mouse();
    check_long_text();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
