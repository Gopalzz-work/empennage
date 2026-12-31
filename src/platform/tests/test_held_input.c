/* A user holds a key or moves the mouse out of the window, or the system cancels a touch. The testkit has no function for
 * this, thus the test sends the events itself. The SDL3 code sends the same events. */

#include <emp_internal/input.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <string.h>

static void count_click(lv_event_t *event)
{
    unsigned int *clicks = lv_event_get_user_data(event);
    (*clicks)++;
}

static void send_key(emp_window_t *window, uint32_t key, bool pressed)
{
    const emp_input_t input = {.kind = EMP_INPUT_KEY, .key = key, .pressed = pressed};
    emp_check(emp_window_input(window, &input) == EMP_OK, "the window accepts the key");
}

static lv_obj_t *make_button(emp_window_t *window, int32_t x, unsigned int *clicks)
{
    lv_obj_t *screen = emp_window_screen(window);
    lv_obj_t *button = lv_button_create(screen);
    lv_obj_set_pos(button, x, 0);
    lv_obj_set_size(button, 100, 40);
    lv_group_add_obj(emp_display_focus_group(lv_obj_get_display(screen)), button);
    emp_check(lv_obj_add_event_cb(button, count_click, LV_EVENT_CLICKED, clicks) != NULL,
              "the button accepts a callback");
    return button;
}

static void check_button(emp_window_t *window)
{
    unsigned int clicks[2] = {0};
    lv_obj_t *first = make_button(window, 0, &clicks[0]);
    lv_obj_t *second = make_button(window, 200, &clicks[1]);
    lv_group_focus_obj(first);
    send_key(window, LV_KEY_ENTER, true);
    send_key(window, LV_KEY_ENTER, true);
    send_key(window, LV_KEY_ENTER, true);
    emp_check(lv_obj_has_state(first, LV_STATE_PRESSED) && clicks[0] == 0U, "the button waits for the release");
    send_key(window, LV_KEY_ENTER, false);
    emp_check(clicks[0] == 1U, "a held Enter key is one click");

    send_key(window, LV_KEY_ENTER, true);
    send_key(window, LV_KEY_NEXT, true);
    send_key(window, LV_KEY_NEXT, false);
    emp_check(lv_obj_has_state(second, LV_STATE_FOCUSED), "Tab moves the focus while the user holds Enter");
    emp_check(!lv_obj_has_state(first, LV_STATE_PRESSED), "the pressed state of the first button ends");
    send_key(window, LV_KEY_ENTER, false);
    emp_check(clicks[0] == 1U && clicks[1] == 0U, "the release of Enter then clicks no button");

    lv_group_focus_obj(first);
    send_key(window, LV_KEY_ENTER, true);
    lv_obj_set_hidden(first, true);
    send_key(window, LV_KEY_ENTER, false);
    emp_check(clicks[0] == 1U && clicks[1] == 0U && !lv_obj_has_state(first, LV_STATE_PRESSED),
              "the app hides the pressed button");
    lv_obj_delete(first);
    lv_obj_delete(second);
}

static void check_fast_text(emp_window_t *window)
{
    lv_obj_t *screen = emp_window_screen(window);
    lv_obj_t *text_area = lv_textarea_create(screen);
    lv_group_add_obj(emp_display_focus_group(lv_obj_get_display(screen)), text_area);
    lv_group_focus_obj(text_area);
    send_key(window, LV_KEY_ENTER, true);
    emp_check(emp_test_text("a") == EMP_OK, "the user types before the release of Enter");
    send_key(window, LV_KEY_ENTER, false);
    emp_check(strcmp(lv_textarea_get_text(text_area), "\na") == 0, "the text is not lost");
    send_key(window, LV_KEY_ENTER, true);
    send_key(window, LV_KEY_ENTER, true);
    send_key(window, LV_KEY_ENTER, false);
    emp_check(strcmp(lv_textarea_get_text(text_area), "\na\n\n") == 0, "a held Enter key makes more lines");
    lv_obj_delete(text_area);
}

static void check_dialog_group(emp_window_t *window)
{
    unsigned int clicks[2] = {0};
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    lv_obj_t *behind = make_button(window, 0, &clicks[0]);
    lv_group_t *old_group = emp_display_focus_group(display);
    lv_group_focus_obj(behind);
    lv_group_t *group = emp_focus_group_create(display);
    emp_check(emp_display_set_focus_group(display, group) == EMP_OK, "a dialog replaces the focus group");
    lv_obj_t *button = make_button(window, 200, &clicks[1]);
    lv_group_focus_obj(button);
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && clicks[0] == 0U && clicks[1] == 1U,
              "only the dialog receives the keys");
    emp_check(emp_display_set_focus_group(display, old_group) == EMP_OK, "the dialog sets the old group again");
    emp_focus_group_delete(group);
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && clicks[0] == 1U, "the old group receives the keys again");
    emp_check(emp_display_set_focus_group(NULL, old_group) == EMP_ERROR_INVALID_ARGUMENT, "a missing display is an error");
    lv_obj_delete(button);
    lv_obj_delete(behind);
}

static void count_cancel(lv_event_t *event)
{
    unsigned int *cancels = lv_event_get_user_data(event);
    (*cancels)++;
}

static void delete_target(lv_event_t *event)
{
    lv_obj_delete(lv_event_get_current_target_obj(event));
}

static void clear_cancel_widget(lv_event_t *event)
{
    if (lv_event_get_key(event) == LV_KEY_ESC) {
        const emp_result_t result = emp_display_set_cancel_widget(lv_event_get_user_data(event), NULL);
        emp_check(result == EMP_OK, "a callback removes the widget for Escape");
    }
}

/* Escape also reaches a dialog in which no widget has the focus. */
static void check_escape(emp_window_t *window)
{
    unsigned int cancels = 0;
    unsigned int clicks = 0;
    lv_obj_t *screen = emp_window_screen(window);
    lv_display_t *display = lv_obj_get_display(screen);
    lv_obj_t *dialog = lv_obj_create(screen);
    emp_check(lv_obj_add_event_cb(dialog, count_cancel, LV_EVENT_CANCEL, &cancels) != NULL, "the dialog has a callback");
    emp_check(emp_test_key(LV_KEY_ESC, 0) == EMP_OK && cancels == 0U, "Escape goes to no widget at the start");
    emp_check(emp_display_set_cancel_widget(display, dialog) == EMP_OK, "the platform accepts the widget");
    emp_check(emp_test_key(LV_KEY_ESC, 0) == EMP_OK && cancels == 1U, "Escape reaches the widget without the focus");
    const emp_input_t held = {.kind = EMP_INPUT_KEY, .key = LV_KEY_ESC, .pressed = true, .repeated = true};
    emp_check(emp_window_input(window, &held) == EMP_OK && cancels == 1U, "a held Escape key is one event");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && emp_test_text("a") == EMP_OK && cancels == 1U,
              "other keys have no effect");

    lv_obj_t *button = make_button(window, 0, &clicks);
    lv_group_focus_obj(button);
    emp_check(lv_obj_add_event_cb(button, clear_cancel_widget, LV_EVENT_KEY, display) != NULL,
              "the button accepts a callback");
    emp_check(emp_test_key(LV_KEY_ESC, 0) == EMP_OK && cancels == 1U, "the widget with the focus gets Escape first");
    lv_obj_delete(button);

    emp_check(emp_display_set_cancel_widget(display, dialog) == EMP_OK &&
                  lv_obj_add_event_cb(dialog, delete_target, LV_EVENT_CANCEL, NULL) != NULL,
              "the dialog closes after Escape");
    emp_check(emp_test_key(LV_KEY_ESC, 0) == EMP_OK && cancels == 2U && emp_test_key(LV_KEY_ESC, 0) == EMP_OK,
              "a deleted widget gets no event");
    emp_check(emp_display_set_cancel_widget(NULL, NULL) == EMP_ERROR_INVALID_ARGUMENT, "a missing display is an error");
}

static void count_enter(lv_event_t *event)
{
    unsigned int *enters = lv_event_get_user_data(event);
    *enters += lv_event_get_key(event) == LV_KEY_ENTER ? 1U : 0U;
}

static void clear_enter_widget(lv_event_t *event)
{
    if (lv_event_get_key(event) == LV_KEY_ENTER) {
        const emp_result_t result = emp_display_set_enter_widget(lv_event_get_user_data(event), NULL);
        emp_check(result == EMP_OK, "a callback removes the widget for Enter");
    }
}

/* Enter also reaches a dialog in which no widget has the focus. */
static void check_enter(emp_window_t *window)
{
    unsigned int enters = 0;
    unsigned int clicks = 0;
    lv_obj_t *screen = emp_window_screen(window);
    lv_display_t *display = lv_obj_get_display(screen);
    lv_obj_t *dialog = lv_obj_create(screen);
    emp_check(lv_obj_add_event_cb(dialog, count_enter, LV_EVENT_KEY, &enters) != NULL, "the dialog has a callback");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && enters == 0U, "Enter goes to no widget at the start");
    emp_check(emp_display_set_enter_widget(display, dialog) == EMP_OK &&
                  emp_display_set_cancel_widget(display, dialog) == EMP_OK,
              "one widget can have both keys");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && enters == 1U, "Enter reaches the widget without the focus");
    send_key(window, LV_KEY_ENTER, true);
    send_key(window, LV_KEY_ENTER, true);
    send_key(window, LV_KEY_ENTER, false);
    emp_check(enters == 2U, "a held Enter key is one event");
    const emp_input_t held = {.kind = EMP_INPUT_KEY, .key = LV_KEY_ENTER, .pressed = true, .repeated = true};
    emp_check(emp_window_input(window, &held) == EMP_OK && enters == 2U, "a repeat without a new press has no effect");
    send_key(window, LV_KEY_ENTER, false);
    emp_check(emp_test_key(LV_KEY_ESC, 0) == EMP_OK && emp_test_text("a") == EMP_OK && enters == 2U,
              "other keys have no effect");
    emp_check(emp_display_set_cancel_widget(display, NULL) == EMP_OK && emp_test_key(LV_KEY_ENTER, 0) == EMP_OK &&
                  enters == 3U,
              "the widget keeps Enter without Escape");

    lv_obj_t *button = make_button(window, 0, &clicks);
    lv_group_focus_obj(button);
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && enters == 4U && clicks == 1U,
              "the widget with the focus also gets Enter");
    emp_check(lv_obj_add_event_cb(button, clear_enter_widget, LV_EVENT_KEY, display) != NULL,
              "the button accepts a callback");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && enters == 4U, "the widget with the focus gets Enter first");
    lv_obj_delete(button);

    emp_check(emp_display_set_enter_widget(display, dialog) == EMP_OK, "the platform accepts the widget again");
    lv_obj_delete(dialog);
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && enters == 4U, "a deleted widget gets no event");
}

static void check_leave(emp_window_t *window)
{
    unsigned int clicks = 0;
    const emp_input_t leave = {.kind = EMP_INPUT_MOUSE_LEAVE};
    lv_obj_t *button = make_button(window, 0, &clicks);
    emp_check(emp_test_mouse_move(20, 20) == EMP_OK && lv_obj_has_state(button, LV_STATE_HOVERED),
              "the mouse is above the button");
    emp_check(emp_window_input(window, &leave) == EMP_OK && !lv_obj_has_state(button, LV_STATE_HOVERED),
              "the hover state ends when the mouse leaves the window");
    emp_check(emp_test_mouse_wheel(1) == EMP_OK, "the wheel has no effect without the mouse");

    emp_check(emp_test_mouse_move(20, 20) == EMP_OK && emp_test_mouse_button(true) == EMP_OK, "the user presses");
    emp_check(emp_window_input(window, &leave) == EMP_OK && lv_obj_has_state(button, LV_STATE_PRESSED),
              "a press continues outside of the window");
    emp_check(emp_test_mouse_button(false) == EMP_OK && clicks == 1U, "the release ends the press");
    lv_obj_delete(button);
}

static void count_lost_press(lv_event_t *event)
{
    unsigned int *lost_presses = lv_event_get_user_data(event);
    (*lost_presses)++;
}

/* The system takes a finger away, for example for its own gesture. */
static void cancel_touch(emp_window_t *window, uint32_t finger)
{
    const emp_input_t input = {.kind = EMP_INPUT_TOUCH_CANCEL, .contact = finger};
    emp_check(emp_window_input(window, &input) == EMP_OK, "the window accepts the end of the touch");
}

static void check_canceled_touch(emp_window_t *window)
{
    unsigned int clicks = 0;
    unsigned int lost_presses = 0;
    lv_obj_t *button = make_button(window, 0, &clicks);
    emp_check(lv_obj_add_event_cb(button, count_lost_press, LV_EVENT_PRESS_LOST, &lost_presses) != NULL,
              "the button accepts a callback");
    cancel_touch(window, 1);
    emp_check(emp_test_touch(1, true, 20, 20) == EMP_OK && emp_test_touch(2, true, 50, 20) == EMP_OK,
              "two fingers touch the button");
    cancel_touch(window, 2);
    emp_check(lv_obj_has_state(button, LV_STATE_PRESSED) && lost_presses == 0U,
              "the end of the second finger has no effect");
    cancel_touch(window, 1);
    emp_check(!lv_obj_has_state(button, LV_STATE_PRESSED) && lost_presses == 1U, "the button loses the press");
    emp_check(clicks == 0U, "a canceled touch is not a click");
    emp_check(!lv_obj_has_state(button, LV_STATE_HOVERED), "the button has no hover state after the touch");
    emp_check(emp_test_run(1000) == EMP_OK && clicks == 0U && lost_presses == 1U, "nothing happens later");
    emp_check(emp_test_touch(2, true, 20, 20) == EMP_OK && emp_test_touch(2, false, 20, 20) == EMP_OK && clicks == 1U,
              "the next touch is a click");
    lv_obj_delete(button);
}

int main(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a window opens");
    emp_check(emp_test_select_window(window) == EMP_OK, "the test selects the window");
    check_button(window);
    check_fast_text(window);
    check_dialog_group(window);
    check_escape(window);
    check_enter(window);
    check_leave(window);
    check_canceled_touch(window);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
