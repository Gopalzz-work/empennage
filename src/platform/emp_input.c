/* The rules for mouse, touch and keyboard input. The SDL3 code and the testkit send the same events. */

#include "focus_private.h"
#include "window_private.h"

#include <emp_internal/core.h>
#include <emp_internal/input.h>
#include <emp_internal/log.h>
#include <emp_internal/system.h>
#include <empennage/key.h>

#include <math.h>
#include <stddef.h>
#include <string.h>

enum {
    OUTSIDE = -30000, /* A position where no widget is. LVGL then removes the hover state. */
    WHEEL_STEP = 100  /* logical pixels, as in web browsers */
};

/* Facts about the event that the app handles now */
static uint32_t current_modifiers;
static bool current_repeated;

uint32_t emp_key_modifiers(void)
{
    return emp_check_ui_call() == EMP_OK ? current_modifiers : 0U;
}

bool emp_key_is_repeated(void)
{
    return emp_check_ui_call() == EMP_OK && current_repeated;
}

/* --- Pointer --- */

static void read_pointer(lv_indev_t *device, lv_indev_data_t *data)
{
    const emp_pointer_t *pointer = lv_indev_get_user_data(device);
    data->point = pointer->position;
    data->state = pointer->pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

int32_t emp_input_coordinate(float value)
{
    if (!(value > (float)OUTSIDE)) {
        return OUTSIDE;
    }
    return value < (float)-OUTSIDE ? (int32_t)floorf(value) : -OUTSIDE;
}

static void send_pointer(emp_pointer_t *pointer, float x, float y, bool pressed)
{
    pointer->position = (lv_point_t){.x = emp_input_coordinate(x), .y = emp_input_coordinate(y)};
    pointer->pressed = pressed;
    lv_indev_read(pointer->device);
}

static void move_mouse(emp_pointer_t *pointer, float x, float y)
{
    if (!pointer->has_finger) {
        send_pointer(pointer, x, y, pointer->pressed);
    }
}

/* A mouse with a pressed button can leave the window and come back, for example to move a slider. */
static void leave_mouse(emp_pointer_t *pointer)
{
    if (!pointer->has_finger && !pointer->pressed) {
        send_pointer(pointer, (float)OUTSIDE, (float)OUTSIDE, false);
    }
}

static void press_mouse(emp_pointer_t *pointer, bool pressed)
{
    if (!pointer->has_finger && pointer->pressed != pressed) {
        pointer->pressed = pressed;
        lv_indev_read(pointer->device);
    }
}

static void add_other_finger(emp_pointer_t *pointer, uint64_t finger)
{
    if (pointer->other_finger_count < EMP_FINGERS_MAX) {
        pointer->other_fingers[pointer->other_finger_count] = finger;
        pointer->other_finger_count++;
    }
}

/* Remembers a finger that has no effect, or forgets it when it leaves the screen. Returns true if the finger was known
 * already. */
static bool track_other_finger(emp_pointer_t *pointer, uint64_t finger, bool pressed)
{
    for (uint32_t i = 0; i < pointer->other_finger_count; i++) {
        if (pointer->other_fingers[i] == finger) {
            if (!pressed) {
                pointer->other_finger_count--;
                pointer->other_fingers[i] = pointer->other_fingers[pointer->other_finger_count];
            }
            return true;
        }
    }
    const bool is_busy = pointer->has_finger || pointer->pressed;
    if (pressed && is_busy) {
        add_other_finger(pointer, finger);
    }
    return is_busy;
}

/* The first finger is the pointer. The mouse and the other fingers have no effect until it leaves the screen. */
static void touch(emp_pointer_t *pointer, const emp_input_t *input)
{
    const bool is_first = pointer->has_finger && pointer->finger == input->contact;
    if (!is_first) {
        if (track_other_finger(pointer, input->contact, input->pressed) || !input->pressed) {
            return;
        }
        pointer->has_finger = true;
        pointer->finger = input->contact;
        /* LVGL removes the hover state later only if the pointer moved above the widget before the press. The mouse can
         * be at the same position already. */
        send_pointer(pointer, (float)OUTSIDE, (float)OUTSIDE, false);
        send_pointer(pointer, input->x, input->y, false);
    }
    send_pointer(pointer, input->x, input->y, input->pressed);
    if (!input->pressed) {
        /* A finger that left the screen is not above a widget. */
        send_pointer(pointer, (float)OUTSIDE, (float)OUTSIDE, false);
        pointer->has_finger = false;
    }
}

/* Ends a touch without a click. */
static void cancel_touch(emp_pointer_t *pointer, uint64_t finger)
{
    if (!pointer->has_finger || pointer->finger != finger) {
        (void)track_other_finger(pointer, finger, false); /* The function only forgets the finger. */
        return;
    }
    lv_indev_wait_release(pointer->device); /* LVGL then sends LV_EVENT_PRESS_LOST at the release. */
    send_pointer(pointer, (float)OUTSIDE, (float)OUTSIDE, false);
    pointer->has_finger = false;
}

/* --- Mouse wheel --- */

lv_obj_t *emp_window_widget_at(const emp_window_t *window, lv_point_t position)
{
    lv_obj_t *const layers[] = {
        lv_display_get_layer_sys(window->display),
        lv_display_get_layer_top(window->display),
        lv_display_get_screen_active(window->display),
    };
    for (size_t i = 0; i < sizeof(layers) / sizeof(layers[0]); i++) {
        lv_obj_t *widget = layers[i] != NULL ? lv_indev_search_obj(layers[i], &position) : NULL;
        if (widget != NULL) {
            return widget;
        }
    }
    return NULL;
}

/* A positive distance moves the content down or right, thus the user sees more of the top or of the left. */
static bool can_scroll(lv_obj_t *widget, int32_t x, int32_t y)
{
    if (!lv_obj_is_scrollable(widget)) {
        return false;
    }
    const lv_dir_t directions = lv_obj_get_scroll_dir(widget);
    return (y > 0 && (directions & LV_DIR_TOP) != 0 && lv_obj_get_scroll_top(widget) > 0) ||
           (y < 0 && (directions & LV_DIR_BOTTOM) != 0 && lv_obj_get_scroll_bottom(widget) > 0) ||
           (x > 0 && (directions & LV_DIR_LEFT) != 0 && lv_obj_get_scroll_left(widget) > 0) ||
           (x < 0 && (directions & LV_DIR_RIGHT) != 0 && lv_obj_get_scroll_right(widget) > 0);
}

/* Scrolls the first widget below the mouse that can move in this direction. If a list is at its end, its parent moves. */
static void scroll(const emp_window_t *window, int32_t x, int32_t y)
{
    lv_obj_t *widget = emp_window_widget_at(window, window->pointer.position);
    if (widget != NULL) {
        lv_obj_update_layout(widget);
    }
    while (widget != NULL && !can_scroll(widget, x, y)) {
        widget = lv_obj_get_parent(widget);
    }
    if (widget != NULL) {
        lv_obj_scroll_by_bounded(widget, x, y, LV_ANIM_OFF);
    }
}

/* Returns the full display pixels of a wheel movement and keeps the rest. A touchpad sends small parts of a step. */
static int32_t wheel_pixels(float steps, float scale, float *rest)
{
    const float limit = 1000.0f;
    const float used_steps = steps > limit ? limit : (steps >= -limit ? steps : -limit);
    const float pixels = *rest + used_steps * (float)WHEEL_STEP * scale;
    const float full = truncf(pixels);
    *rest = pixels - full;
    return (int32_t)full;
}

static void turn_wheel(emp_window_t *window, const emp_input_t *input)
{
    emp_pointer_t *pointer = &window->pointer;
    const float scale = emp_display_scale(window->display);
    /* A turn to the right shows more of the right side, thus the content moves left. */
    const int32_t x = -wheel_pixels(input->x, scale, &pointer->wheel_rest_x);
    const int32_t y = wheel_pixels(input->y, scale, &pointer->wheel_rest_y);
    if (y != 0) {
        scroll(window, 0, y);
    }
    if (x != 0 && !window->closing) {
        scroll(window, x, 0);
    }
}

/* --- Keys --- */

/* The text commands. The user presses each letter with Ctrl. */
static const struct {
    uint32_t letter;
    uint32_t command;
} commands[] = {
    {'c', EMP_KEY_COPY},
    {'x', EMP_KEY_CUT},
    {'v', EMP_KEY_PASTE},
    {'a', EMP_KEY_SELECT_ALL},
};

/* Returns true for a key that has the same meaning with and without modifiers. */
static bool is_special_key(uint32_t key)
{
    switch (key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
    case LV_KEY_LEFT:
    case LV_KEY_RIGHT:
    case LV_KEY_HOME:
    case LV_KEY_END:
    case LV_KEY_BACKSPACE:
    case LV_KEY_DEL:
    case LV_KEY_ENTER:
    case LV_KEY_ESC:
    case LV_KEY_NEXT:
    case EMP_KEY_PAGE_UP:
    case EMP_KEY_PAGE_DOWN:
        return true;
    default:
        return key >= EMP_KEY_F1 && key <= EMP_KEY_F12 && (key - EMP_KEY_F1) % 0x100U == 0U;
    }
}

bool emp_input_set_key(emp_input_t *input, uint32_t key, uint32_t modifiers)
{
    input->kind = EMP_INPUT_KEY;
    input->key = key >= 'A' && key <= 'Z' ? key - 'A' + 'a' : key; /* A key has one character, also with Shift. */
    input->modifiers = modifiers;
    if (key == LV_KEY_PREV) {
        input->key = LV_KEY_NEXT; /* emp_window_input handles Shift+Tab. */
        input->modifiers |= EMP_MODIFIER_SHIFT;
    }
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        if (key == commands[i].command) {
            input->key = commands[i].letter;
            input->modifiers |= EMP_MODIFIER_CONTROL;
        }
        /* AltGr of some keyboards is Ctrl and Alt together. It makes characters and not commands. */
        if (input->key == commands[i].letter && (input->modifiers & EMP_MODIFIER_CONTROL) != 0U &&
            (input->modifiers & EMP_MODIFIER_ALT) == 0U) {
            input->key = commands[i].command;
            return true;
        }
    }
    return is_special_key(input->key);
}

/* --- State --- */

bool emp_window_is_pressed(const emp_window_t *window)
{
    return window->pointer.pressed || window->pointer.has_finger || window->keyboard.enter_pressed;
}

/* --- Keyboard --- */

static void read_keyboard(lv_indev_t *device, lv_indev_data_t *data)
{
    const emp_keyboard_t *keyboard = lv_indev_get_user_data(device);
    data->key = keyboard->key;
    data->state = keyboard->pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

/* LVGL has rules for Enter, Escape and Tab in its input device, for example the focus state of the keyboard. */
static void send_key(emp_keyboard_t *keyboard, uint32_t key, bool pressed)
{
    keyboard->key = key;
    keyboard->pressed = pressed;
    lv_indev_read(keyboard->device);
}

static lv_obj_t *focused_widget(const emp_keyboard_t *keyboard)
{
    return keyboard->focus_group != NULL ? lv_group_get_focused(keyboard->focus_group) : NULL;
}

/* The press of Enter can delete the widget, for example in on_submit of a text input. LVGL cannot find out if a pointer
 * belongs to a deleted widget. */
static void forget_enter_widget(lv_event_t *event)
{
    emp_keyboard_t *keyboard = lv_event_get_user_data(event);
    keyboard->enter_widget = NULL;
}

/* Returns NULL if LVGL deleted the widget already. */
static lv_obj_t *take_enter_widget(emp_keyboard_t *keyboard)
{
    lv_obj_t *widget = keyboard->enter_widget;
    keyboard->enter_widget = NULL;
    if (widget != NULL) {
        (void)lv_obj_remove_event_cb_with_user_data(widget, forget_enter_widget, keyboard); /* It is always there. */
    }
    return widget;
}

/* LVGL sends the release and the click to the widget that has the focus now. If this is not the widget that received
 * the press, the click would be wrong, for example in a dialog that the press opened. */
static void release_enter(emp_keyboard_t *keyboard, bool click)
{
    if (!keyboard->enter_pressed) {
        return;
    }
    keyboard->enter_pressed = false;
    emp_focus_before_key(keyboard->focus_group);
    lv_obj_t *pressed_widget = keyboard->enter_widget;
    /* LVGL sends no release to a disabled widget, thus its pressed state must end with LV_EVENT_PRESS_LOST. */
    const bool accepted = click && focused_widget(keyboard) == pressed_widget &&
                          (pressed_widget == NULL || !lv_obj_has_state(pressed_widget, LV_STATE_DISABLED));
    if (!accepted) {
        lv_indev_wait_release(keyboard->device); /* LVGL ignores the release. */
    }
    send_key(keyboard, LV_KEY_ENTER, false);
    lv_obj_t *widget = take_enter_widget(keyboard);
    if (!accepted && widget != NULL) {
        (void)lv_obj_send_event(widget, LV_EVENT_PRESS_LOST, keyboard->device);
    }
}

/* The widget with the focus got Enter already. If its callback deleted it or moved the focus, the press had its effect. A
 * callback can also close a dialog, and the next dialog must not get the same press. */
static void send_enter_to_fallback(const emp_keyboard_t *keyboard, uint32_t changes)
{
    const emp_fallback_t *enter = &keyboard->enter;
    if (enter->widget != NULL && enter->changes == changes && !current_repeated && keyboard->enter_widget != NULL &&
        keyboard->enter_widget == focused_widget(keyboard)) {
        uint32_t key = LV_KEY_ENTER;
        (void)lv_obj_send_event(enter->widget, LV_EVENT_KEY, &key);
    }
}

static void press_enter(emp_keyboard_t *keyboard)
{
    emp_focus_before_key(keyboard->focus_group);
    if (!keyboard->enter_pressed) {
        keyboard->enter_pressed = true;
        lv_obj_t *widget = focused_widget(keyboard);
        const bool is_watched =
            widget != NULL && lv_obj_add_event_cb(widget, forget_enter_widget, LV_EVENT_DELETE, keyboard) != NULL;
        keyboard->enter_widget = is_watched ? widget : NULL;
        const uint32_t changes = keyboard->enter.changes;
        send_key(keyboard, LV_KEY_ENTER, true);
        send_enter_to_fallback(keyboard, changes);
    } else if (keyboard->focus_group != NULL && focused_widget(keyboard) == keyboard->enter_widget) {
        /* The user holds the key. A text input gets more lines, but a button gets no more clicks. */
        (void)lv_group_send_data(keyboard->focus_group, LV_KEY_ENTER);
    }
}

/* LVGL sends Escape only to the widget with the focus. */
static void press_escape(emp_keyboard_t *keyboard)
{
    const uint32_t changes = keyboard->cancel.changes;
    send_key(keyboard, LV_KEY_ESC, true);
    send_key(keyboard, LV_KEY_ESC, false);
    /* The widget with the focus can close a dialog, and the next dialog must stay open. */
    if (keyboard->cancel.widget != NULL && keyboard->cancel.changes == changes && !current_repeated) {
        (void)lv_obj_send_event(keyboard->cancel.widget, LV_EVENT_CANCEL, keyboard->device);
    }
}

/* key is LV_KEY_NEXT or LV_KEY_PREV. Each round goes to the next widget. */
static void move_focus(emp_keyboard_t *keyboard, uint32_t key)
{
    lv_group_t *group = keyboard->focus_group;
    emp_focus_begin_move(group);
    const uint32_t count = lv_group_get_obj_count(group);
    bool must_move = true;
    for (uint32_t i = 0; i < count && must_move; i++) {
        send_key(keyboard, key, true);
        send_key(keyboard, key, false);
        must_move = keyboard->focus_group == group && emp_focus_must_move_on(group);
    }
    emp_focus_end_move(group);
}

/* Only Enter has a pressed state. Each other key has its effect when the user presses it. */
static void press_key(emp_keyboard_t *keyboard, uint32_t key)
{
    emp_focus_before_key(keyboard->focus_group);
    if (key == LV_KEY_NEXT || key == LV_KEY_PREV) {
        release_enter(keyboard, false);
        move_focus(keyboard, key);
    } else if (key == LV_KEY_ESC) {
        release_enter(keyboard, false);
        press_escape(keyboard);
    } else if (keyboard->focus_group != NULL) {
        (void)lv_group_send_data(keyboard->focus_group, key);
    }
}

static void handle_key(emp_keyboard_t *keyboard, const emp_input_t *input)
{
    const bool is_back_tab = input->key == LV_KEY_NEXT && (input->modifiers & EMP_MODIFIER_SHIFT) != 0U;
    const uint32_t key = is_back_tab ? (uint32_t)LV_KEY_PREV : input->key;
    if (key == LV_KEY_ENTER) {
        if (input->pressed) {
            press_enter(keyboard);
        } else {
            release_enter(keyboard, true);
        }
    } else if (input->pressed) {
        press_key(keyboard, key);
    }
}

static void type_text(emp_window_t *window, const char *text)
{
    const uint8_t *position = (const uint8_t *)text;
    while (*position != 0U && !window->closing) {
        uint32_t key = 0;
        const uint32_t character = emp_next_character(&position, &key);
        /* A callback can change the focus group, thus the code reads it for each character. */
        lv_group_t *group = window->keyboard.focus_group;
        if (!emp_is_control_character(character) && group != NULL) {
            emp_focus_before_key(group);
            (void)lv_group_send_data(group, key);
        }
    }
}

/* --- Input filter --- */

static emp_input_filter_fn_t input_filter;

void emp_platform_set_input_filter(emp_input_filter_fn_t filter)
{
    input_filter = filter;
}

/* Returns true for the finger that is the pointer, and for a finger that has no effect. */
static bool is_known_finger(const emp_pointer_t *pointer, uint64_t finger)
{
    bool is_known = pointer->has_finger && pointer->finger == finger;
    for (uint32_t i = 0; i < pointer->other_finger_count && !is_known; i++) {
        is_known = pointer->other_fingers[i] == finger;
    }
    return is_known;
}

/* Returns true if the filter keeps the event. If the app does not know the start of a press, the release has no effect:
 * press_mouse, touch and release_enter ignore it. Thus the filter needs only the start. */
static bool is_kept(emp_window_t *window, const emp_input_t *input)
{
    emp_pointer_t *pointer = &window->pointer;
    switch (input->kind) {
    case EMP_INPUT_MOUSE_MOVE:
    case EMP_INPUT_MOUSE_LEAVE:
        return input_filter(window, input) && !pointer->pressed;
    case EMP_INPUT_MOUSE_BUTTON:
    case EMP_INPUT_KEY:
        return input->pressed && input_filter(window, input);
    case EMP_INPUT_MOUSE_WHEEL:
    case EMP_INPUT_TEXT:
        return input_filter(window, input);
    case EMP_INPUT_TOUCH:
        if (!input->pressed || is_known_finger(pointer, input->contact) || !input_filter(window, input)) {
            return false;
        }
        add_other_finger(pointer, input->contact); /* The next events of this finger have no effect on the app. */
        return true;
    default:
        return false;
    }
}

/* --- Events --- */

static void request_close(emp_window_t *window)
{
    if (window->on_close == NULL || window->on_close(window, window->user_data)) {
        window->closing = true;
    }
}

static emp_result_t handle_input(emp_window_t *window, const emp_input_t *input)
{
    switch (input->kind) {
    case EMP_INPUT_MOUSE_MOVE:
        move_mouse(&window->pointer, input->x, input->y);
        return EMP_OK;
    case EMP_INPUT_MOUSE_LEAVE:
        leave_mouse(&window->pointer);
        return EMP_OK;
    case EMP_INPUT_MOUSE_BUTTON:
        press_mouse(&window->pointer, input->pressed);
        return EMP_OK;
    case EMP_INPUT_MOUSE_WHEEL:
        turn_wheel(window, input);
        return EMP_OK;
    case EMP_INPUT_TOUCH:
        touch(&window->pointer, input);
        return EMP_OK;
    case EMP_INPUT_TOUCH_CANCEL:
        cancel_touch(&window->pointer, input->contact);
        return EMP_OK;
    case EMP_INPUT_KEY:
        handle_key(&window->keyboard, input);
        return EMP_OK;
    case EMP_INPUT_TEXT:
        if (input->text == NULL) {
            emp_log(EMP_LOG_ERROR, "An input event for text has no text.");
            return EMP_ERROR_INVALID_ARGUMENT;
        }
        type_text(window, input->text);
        return EMP_OK;
    case EMP_INPUT_SIZE:
        return emp_window_resized(window, emp_input_coordinate(input->x), emp_input_coordinate(input->y));
    case EMP_INPUT_SCALE:
        return emp_display_set_scale(window->display, input->scale);
    case EMP_INPUT_PIXEL_ORDER:
        return emp_window_set_pixel_order(window, input->pixel_order);
    case EMP_INPUT_CLOSE:
        request_close(window);
        return EMP_OK;
    default:
        return EMP_ERROR_INVALID_ARGUMENT;
    }
}

emp_result_t emp_window_input(emp_window_t *window, const emp_input_t *input)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    if (input == NULL || !emp_window_is_open(window)) {
        emp_log(EMP_LOG_ERROR, "The input is for a window that is not open.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (window->closing) {
        return EMP_OK;
    }
    const uint32_t outer_modifiers = current_modifiers;
    const bool outer_repeated = current_repeated;
    current_modifiers = input->modifiers;
    current_repeated = input->repeated;
    /* LVGL 9.6.1 searches the widget below the mouse on the default display, not on the display of the device. */
    lv_display_t *outer_display = lv_display_get_default();
    lv_display_set_default(window->display);
    emp_windows_begin_callbacks();
    emp_result_t result = EMP_OK;
    if (input_filter == NULL || (!is_kept(window, input) && !window->closing)) {
        result = handle_input(window, input);
    }
    lv_display_set_default(outer_display);
    emp_windows_end_callbacks();
    current_modifiers = outer_modifiers;
    current_repeated = outer_repeated;
    return result;
}

/* --- Focus group --- */

lv_group_t *emp_display_focus_group(const lv_display_t *display)
{
    const emp_window_t *window = emp_window_of_display(display);
    return window != NULL ? window->keyboard.focus_group : NULL;
}

lv_group_t *emp_window_focus_group(const emp_window_t *window)
{
    if (emp_check_ui_call() != EMP_OK || !emp_window_is_open(window) || window->closing) {
        return NULL;
    }
    return window->keyboard.focus_group;
}

void emp_window_use_focus_group(emp_window_t *window, lv_group_t *group)
{
    emp_keyboard_t *keyboard = &window->keyboard;
    lv_group_t *old_group = keyboard->focus_group;
    if (old_group == group) {
        return;
    }
    keyboard->focus_group = group;
    lv_indev_set_group(keyboard->device, group);
    emp_focus_leave(old_group);
    /* A callback for the focus can delete the group, select a different one or close the window. */
    if (keyboard->focus_group == group) {
        emp_focus_enter(group);
    }
}

emp_result_t emp_display_set_focus_group(lv_display_t *display, lv_group_t *group)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    emp_window_t *window = emp_window_of_display(display);
    if (window == NULL || !emp_focus_group_is_valid(group)) {
        emp_log(EMP_LOG_ERROR, "A focus group needs a window of Empennage and the function emp_focus_group_create.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    emp_window_use_focus_group(window, group);
    return EMP_OK;
}

/* --- Escape and Enter --- */

static void forget_fallback(lv_event_t *event)
{
    emp_fallback_t *fallback = lv_event_get_user_data(event);
    fallback->widget = NULL;
    fallback->changes++;
}

static void clear_fallback(emp_fallback_t *fallback)
{
    if (fallback->widget != NULL) {
        /* The callback is always there. One widget can have it for both keys. */
        (void)lv_obj_remove_event_cb_with_user_data(fallback->widget, forget_fallback, fallback);
        fallback->widget = NULL;
    }
    fallback->changes++;
}

static emp_result_t set_fallback(emp_fallback_t *fallback, lv_obj_t *widget)
{
    clear_fallback(fallback);
    if (widget == NULL) {
        return EMP_OK;
    }
    if (lv_obj_add_event_cb(widget, forget_fallback, LV_EVENT_DELETE, fallback) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    fallback->widget = widget;
    return EMP_OK;
}

emp_result_t emp_display_set_cancel_widget(lv_display_t *display, lv_obj_t *widget)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    emp_window_t *window = emp_window_of_display(display);
    if (window == NULL) {
        emp_log(EMP_LOG_ERROR, "Only the display of an open window has a widget for Escape.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return set_fallback(&window->keyboard.cancel, widget);
}

emp_result_t emp_display_set_enter_widget(lv_display_t *display, lv_obj_t *widget)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    emp_window_t *window = emp_window_of_display(display);
    if (window == NULL) {
        emp_log(EMP_LOG_ERROR, "Only the display of an open window has a widget for Enter.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return set_fallback(&window->keyboard.enter, widget);
}

/* --- Start and stop --- */

/* Makes a device that LVGL reads only after an event. While a button is pressed, LVGL also reads it with a timer to
 * find a long press. */
static lv_indev_t *make_device(lv_display_t *display, lv_indev_type_t type, lv_indev_read_cb_t read, void *user_data)
{
    lv_indev_t *device = lv_indev_create();
    if (device != NULL) {
        lv_indev_set_type(device, type);
        lv_indev_set_mode(device, LV_INDEV_MODE_EVENT);
        lv_indev_set_display(device, display);
        lv_indev_set_user_data(device, user_data);
        lv_indev_set_read_cb(device, read);
    }
    return device;
}

emp_result_t emp_window_input_start(emp_window_t *window)
{
    emp_pointer_t *pointer = &window->pointer;
    emp_keyboard_t *keyboard = &window->keyboard;
    pointer->position = (lv_point_t){.x = OUTSIDE, .y = OUTSIDE};
    pointer->device = make_device(window->display, LV_INDEV_TYPE_POINTER, read_pointer, pointer);
    keyboard->device = make_device(window->display, LV_INDEV_TYPE_KEYPAD, read_keyboard, keyboard);
    keyboard->own_group = emp_focus_group_create(window->display);
    keyboard->focus_group = keyboard->own_group;
    if (pointer->device == NULL || keyboard->device == NULL || keyboard->own_group == NULL) {
        emp_window_input_stop(window);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_indev_set_group(keyboard->device, keyboard->own_group);
    return EMP_OK;
}

void emp_window_input_stop(emp_window_t *window)
{
    clear_fallback(&window->keyboard.cancel);
    clear_fallback(&window->keyboard.enter);
    /* After a swipe, LVGL has an animation for the device, and lv_indev_delete does not delete it. For NULL, lv_anim_delete
     * deletes all animations. */
    if (window->pointer.device != NULL) {
        (void)lv_anim_delete(window->pointer.device, NULL); /* Usually there is none. */
    }
    lv_indev_delete(window->pointer.device);
    lv_indev_delete(window->keyboard.device);
    lv_group_t *group = window->keyboard.own_group;
    window->pointer.device = NULL;
    (void)take_enter_widget(&window->keyboard); /* The widgets still exist. */
    window->keyboard = (emp_keyboard_t){0};
    emp_focus_group_delete(group);
}
