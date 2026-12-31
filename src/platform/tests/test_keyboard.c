/* The keyboard reaches the widget with the focus. */

#include <empennage/key.h>
#include <empennage/log.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <stdio.h>
#include <string.h>

enum { MESSAGE_SIZE = 256 };

typedef struct received {
    unsigned int clicks;
    uint32_t last_key;
    uint32_t last_modifiers;
    unsigned int presses; /* keys and characters from a new press */
    unsigned int repeats; /* keys and characters from a key that the user holds */
    lv_obj_t *next; /* Enter moves the focus to this widget. */
} received_t;

static void receive(lv_event_t *event)
{
    received_t *received = lv_event_get_user_data(event);
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_CLICKED) {
        received->clicks++;
    } else if (code == LV_EVENT_FOCUSED) {
        received->last_modifiers = emp_key_modifiers();
    } else if (code == LV_EVENT_KEY) {
        received->last_key = lv_event_get_key(event);
        received->last_modifiers = emp_key_modifiers();
        received->presses += emp_key_is_repeated() ? 0U : 1U;
        received->repeats += emp_key_is_repeated() ? 1U : 0U;
        if (received->last_key == LV_KEY_ENTER && received->next != NULL) {
            lv_group_focus_obj(received->next);
        }
    }
}

/* Returns the group that receives the keys of the window. */
static lv_group_t *keyboard_group(void)
{
    for (lv_indev_t *device = lv_indev_get_next(NULL); device != NULL; device = lv_indev_get_next(device)) {
        if (lv_indev_get_type(device) == LV_INDEV_TYPE_KEYPAD) {
            return lv_indev_get_group(device);
        }
    }
    return NULL;
}

static lv_obj_t *make_button(int32_t x, received_t *received)
{
    lv_obj_t *button = lv_button_create(emp_test_screen());
    lv_obj_set_pos(button, x, 0);
    lv_obj_set_size(button, 100, 40);
    lv_group_add_obj(keyboard_group(), button);
    emp_check(lv_obj_add_event_cb(button, receive, LV_EVENT_ALL, received) != NULL, "the button accepts a callback");
    return button;
}

static void check_focus(void)
{
    received_t received[2] = {0};
    lv_obj_t *first = make_button(0, &received[0]);
    lv_obj_t *second = make_button(200, &received[1]);

    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && lv_obj_has_state(first, LV_STATE_FOCUSED),
              "the first Tab goes to the first widget");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK, "the user presses Tab");
    emp_check(lv_obj_has_state(second, LV_STATE_FOCUSED), "Tab moves the focus");
    emp_check(lv_obj_has_state(second, LV_STATE_FOCUS_KEY), "the focus ring shows after a key");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK, "the user presses Enter");
    emp_check(received[0].clicks == 0U && received[1].clicks == 1U, "Enter clicks the widget with the focus");
    emp_check(!lv_obj_has_state(second, LV_STATE_PRESSED), "the pressed state ends");

    emp_check(emp_test_key(LV_KEY_NEXT, EMP_MODIFIER_SHIFT) == EMP_OK, "the user presses Shift and Tab");
    emp_check(lv_obj_has_state(first, LV_STATE_FOCUSED), "Shift and Tab move the focus back");
    emp_check(emp_test_key(LV_KEY_PREV, 0) == EMP_OK && lv_obj_has_state(second, LV_STATE_FOCUSED),
              "LV_KEY_PREV moves the focus back");
    emp_check(received[1].last_modifiers == EMP_MODIFIER_SHIFT, "LV_KEY_PREV is Tab with the Shift key");

    emp_check(emp_test_click(first) == EMP_OK, "the user clicks the other button");
    emp_check(lv_obj_has_state(first, LV_STATE_FOCUSED), "a click moves the focus");
    emp_check(!lv_obj_has_state(first, LV_STATE_FOCUS_KEY), "the focus ring does not show after a click");
    lv_obj_delete(first);
    lv_obj_delete(second);
}

static void check_keys(void)
{
    received_t received = {0};
    lv_obj_t *button = make_button(0, &received);
    lv_group_focus_obj(button);
    emp_check(emp_test_key(EMP_KEY_COPY, EMP_MODIFIER_CONTROL) == EMP_OK, "the user presses Ctrl and C");
    emp_check(received.last_key == EMP_KEY_COPY, "the widget receives a key that LVGL does not have");
    emp_check(received.last_modifiers == EMP_MODIFIER_CONTROL, "the widget can read the modifiers");
    emp_check(emp_key_modifiers() == 0U, "after the event, no modifier is active");
    lv_obj_add_state(button, LV_STATE_DISABLED);
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && received.clicks == 0U, "a disabled widget gets no click");
    lv_obj_delete(button);
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && emp_test_text("a") == EMP_OK,
              "keys without a widget have no effect");
}

static void check_shortcuts(void)
{
    static const struct {
        uint32_t key;
        uint32_t modifiers;
        uint32_t expected;
        uint32_t expected_modifiers;
        const char *name;
    } keys[] = {
        {'c', EMP_MODIFIER_CONTROL, EMP_KEY_COPY, EMP_MODIFIER_CONTROL, "Ctrl+C copies"},
        {'x', EMP_MODIFIER_CONTROL, EMP_KEY_CUT, EMP_MODIFIER_CONTROL, "Ctrl+X cuts"},
        {'v', EMP_MODIFIER_CONTROL, EMP_KEY_PASTE, EMP_MODIFIER_CONTROL, "Ctrl+V pastes"},
        {'A', EMP_MODIFIER_CONTROL, EMP_KEY_SELECT_ALL, EMP_MODIFIER_CONTROL, "Ctrl+A selects all"},
        {'c', EMP_MODIFIER_CONTROL | EMP_MODIFIER_SHIFT, EMP_KEY_COPY, EMP_MODIFIER_CONTROL | EMP_MODIFIER_SHIFT,
         "Shift does not change a command"},
        {EMP_KEY_PASTE, 0, EMP_KEY_PASTE, EMP_MODIFIER_CONTROL, "EMP_KEY_PASTE is V with the Ctrl key"},
        {LV_KEY_LEFT, EMP_MODIFIER_CONTROL, LV_KEY_LEFT, EMP_MODIFIER_CONTROL, "an arrow key keeps its modifiers"},
    };
    received_t received = {0};
    lv_obj_t *button = make_button(0, &received);
    lv_group_focus_obj(button);
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        received.last_key = 0;
        emp_check(emp_test_key(keys[i].key, keys[i].modifiers) == EMP_OK && received.last_key == keys[i].expected &&
                      received.last_modifiers == keys[i].expected_modifiers,
                  keys[i].name);
    }
    lv_obj_delete(button);
}

static void keep_message(emp_log_level_t level, const char *message, void *user_data)
{
    if (level == EMP_LOG_ERROR) {
        (void)snprintf(user_data, MESSAGE_SIZE, "%s", message);
    }
}

/* A test must not pass for a shortcut that no user can use. */
static void check_ignored_keys(void)
{
    static const struct {
        uint32_t key;
        uint32_t modifiers;
        const char *name; /* in the log */
    } keys[] = {
        {'s', EMP_MODIFIER_CONTROL, " Ctrl+S."},
        {'s', 0, " S."},
        {'v', EMP_MODIFIER_CONTROL | EMP_MODIFIER_ALT, " Ctrl+Alt+V."},
        {EMP_KEY_PASTE, EMP_MODIFIER_ALT, " Ctrl+Alt+V."},
        {' ', EMP_MODIFIER_SHIFT, " Shift+Space."},
        {EMP_KEY_F12 + 0x100, 0, " 0x120C00."},
        {EMP_KEY_F1 + 1, 0, " 0x120001."},
    };
    received_t received = {0};
    lv_obj_t *button = make_button(0, &received);
    lv_group_focus_obj(button);
    char message[MESSAGE_SIZE];
    emp_log_set(keep_message, message);
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        message[0] = '\0';
        emp_check(emp_test_key(keys[i].key, keys[i].modifiers) == EMP_ERROR_NOT_SUPPORTED && received.presses == 0U,
                  "a key that a window ignores is an error");
        emp_check(strstr(message, keys[i].name) != NULL, keys[i].name);
    }
    emp_log_set(NULL, NULL);
    lv_obj_delete(button);
}

static void check_held_character(void)
{
    received_t received = {0};
    lv_obj_t *button = make_button(0, &received);
    lv_group_focus_obj(button);
    emp_check(emp_test_hold_text(" ", 3) == EMP_OK, "the user holds Space");
    emp_check(received.presses == 1U && received.repeats == 3U && received.last_key == ' ',
              "the widget can see which characters come from the held key");
    emp_check(!emp_key_is_repeated(), "after the event, no key is held");
    emp_check(emp_test_text(" ") == EMP_OK && received.presses == 2U, "the next press is a new one");
    lv_obj_delete(button);
}

/* The release of Enter must not click the widget that got the focus from the press. */
static void check_enter_moves_focus(void)
{
    received_t first = {0};
    received_t second = {0};
    lv_obj_t *first_button = make_button(0, &first);
    lv_obj_t *second_button = make_button(200, &second);
    first.next = second_button;
    lv_group_focus_obj(first_button);
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK, "the user presses Enter");
    emp_check(lv_obj_has_state(second_button, LV_STATE_FOCUSED), "the callback moves the focus");
    emp_check(first.clicks == 0U && second.clicks == 0U, "the release of the key clicks no widget");
    emp_check(!lv_obj_has_state(first_button, LV_STATE_PRESSED), "the pressed state of the first widget ends");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && second.clicks == 1U, "the next Enter clicks the new widget");
    lv_obj_delete(first_button);
    lv_obj_delete(second_button);
}

static void check_text(void)
{
    lv_obj_t *text_area = lv_textarea_create(emp_test_screen());
    lv_group_add_obj(keyboard_group(), text_area);
    lv_group_focus_obj(text_area);
    /* a, space, e with acute, euro sign, smiling face: characters of 1 to 4 bytes */
    static const char typed[] = "a \xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80";
    emp_check(emp_test_text(typed) == EMP_OK, "the user types UTF-8 text");
    emp_check(strcmp(lv_textarea_get_text(text_area), typed) == 0, "the widget receives the text");
    emp_check(emp_test_run(20) == EMP_OK, "the widget draws the text");

    lv_textarea_set_text(text_area, "");
    /* a wrong first byte, a character that is too long, a surrogate, a control character, a cut character */
    emp_check(emp_test_text("1\xFF" "2\xC0\xAF" "3\xED\xA0\x80" "4\n5\xE2\x82") == EMP_OK, "wrong bytes cause no error");
    emp_check(strcmp(lv_textarea_get_text(text_area), "12345") == 0, "wrong bytes and control characters are skipped");

    emp_check(emp_test_key(EMP_KEY_PAGE_DOWN, 0) == EMP_OK &&
                  emp_test_key(EMP_KEY_COPY, EMP_MODIFIER_CONTROL) == EMP_OK && emp_test_key(EMP_KEY_F12, 0) == EMP_OK &&
                  strcmp(lv_textarea_get_text(text_area), "12345") == 0,
              "a key that LVGL does not have inserts no character");

    emp_check(emp_test_key(LV_KEY_BACKSPACE, 0) == EMP_OK, "the user presses Backspace");
    emp_check(strcmp(lv_textarea_get_text(text_area), "1234") == 0, "Backspace removes a character");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK, "the user presses Enter");
    emp_check(strcmp(lv_textarea_get_text(text_area), "1234\n") == 0, "Enter starts a new line");
    emp_check(emp_test_text(NULL) == EMP_ERROR_INVALID_ARGUMENT, "a missing text is an error");
    lv_obj_delete(text_area);
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_focus();
    check_keys();
    check_shortcuts();
    check_ignored_keys();
    check_held_character();
    check_enter_moves_focus();
    check_text();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
