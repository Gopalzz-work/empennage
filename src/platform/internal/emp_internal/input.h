/* Input events for a window. The SDL3 code and the testkit send the same events, thus a test uses the same path as a
 * user. */

#ifndef EMP_INTERNAL_INPUT_H
#define EMP_INTERNAL_INPUT_H

#include <empennage/core.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum emp_input_kind {
    EMP_INPUT_MOUSE_MOVE,   /* x, y */
    EMP_INPUT_MOUSE_LEAVE,  /* The mouse left the window. No widget has the hover state. */
    EMP_INPUT_MOUSE_BUTTON, /* pressed. Only the left button. */
    EMP_INPUT_MOUSE_WHEEL,  /* x, y: wheel steps. Positive is right and up. */
    EMP_INPUT_TOUCH,        /* contact, pressed, x, y. A move is one more event with pressed = true. */
    EMP_INPUT_KEY,          /* key, modifiers, pressed. For keys that make no text. */
    EMP_INPUT_TEXT,         /* text */
    EMP_INPUT_SIZE,         /* x, y: the new size of the display */
    EMP_INPUT_SCALE,        /* scale: the new display scale */
    EMP_INPUT_CLOSE,        /* The user wants to close the window. */
    EMP_INPUT_TOUCH_CANCEL, /* contact. The system took the finger away, thus the touch is not a click. */
    EMP_INPUT_PIXEL_ORDER   /* pixel_order: the order of the monitor that shows the window now */
} emp_input_kind_t;

/* The comment of each kind names the fields that it uses. Positions and sizes are in display pixels, not in logical
 * pixels. */
typedef struct emp_input {
    emp_input_kind_t kind;
    bool pressed;
    float x;
    float y;
    float scale;
    uint64_t contact;   /* identifies one finger */
    uint32_t key;       /* a value of lv_key_t or emp_key_t */
    uint32_t modifiers; /* flags of emp_modifier_t */
    const char *text;   /* UTF-8. Invalid bytes are skipped. */
    bool repeated;      /* EMP_INPUT_KEY and EMP_INPUT_TEXT: the user holds the key. */
    emp_subpixel_t pixel_order; /* EMP_SUBPIXEL_RGB, EMP_SUBPIXEL_BGR, or EMP_SUBPIXEL_OFF for grayscale text */
} emp_input_t;

/* Sends one input event to the widgets of the window. The callbacks of the widgets run before the function returns. */
emp_result_t emp_window_input(emp_window_t *window, const emp_input_t *input);

/* Makes the EMP_INPUT_KEY event that a window sends for a key. It has the rules for the
 * commands, for example Ctrl+C. The caller sets pressed and repeated.
 * key is a value of lv_key_t or emp_key_t, or the character on the key, for example 'c'. LV_KEY_PREV is Tab with Shift,
 * and EMP_KEY_COPY is C with Ctrl. The same is true for the other commands.
 * Returns false if a window sends no such event: a character without a command, or an unknown key. The character of a
 * key is a separate event, EMP_INPUT_TEXT. key and modifiers of the event then name the key that the caller asked for. */
bool emp_input_set_key(emp_input_t *input, uint32_t key, uint32_t modifiers);

/* Returns the open window of a display, or NULL. */
emp_window_t *emp_window_of_display(const lv_display_t *display);

/* Returns the widget that gets a click at this position in display pixels, or NULL. */
lv_obj_t *emp_window_widget_at(const emp_window_t *window, lv_point_t position);

/* Returns true while the user holds the mouse button, a finger or Enter. A new press then has no effect. */
bool emp_window_is_pressed(const emp_window_t *window);

/* Rounds a position down to a full display pixel from -30000 to 30000. It accepts each value, also infinity and "not a
 * number". */
int32_t emp_input_coordinate(float value);

/* Sees an input event before the app. Returns true to keep the event from the app. The filter receives only the events of
 * the pointer, the wheel, a finger, a key and a text. The app always gets the size, the scale, the request to close the
 * window and the cancel of a touch.
 * A press and its release have the same receiver:
 * - The filter receives the start of a press, but not its release. If it keeps the press, the release has no effect on
 *   the app. For a finger, this is also true for each move.
 * - While the app has a press of the pointer, the app gets each move. The filter also sees it, but cannot keep it.
 * The filter can close windows. */
typedef bool (*emp_input_filter_fn_t)(emp_window_t *window, const emp_input_t *input);

/* Sets the filter of all windows. NULL removes it, and emp_stop also removes it. Only the devtools module calls it. */
void emp_platform_set_input_filter(emp_input_filter_fn_t filter);

/* Sets the function that runs after the callbacks of each input event and after each step of the event loop. No widget
 * handles an event then, thus the function can add a callback to each widget, and delete each widget. emp_stop removes
 * the function. Only the component module calls it. */
void emp_platform_on_end_callbacks(void (*end_callbacks)(void));

/* The LVGL group whose widgets receive the keyboard input of a display. Each window has its own group, and a component
 * adds its widget to the group of its display. Returns NULL if the display does not belong to a window. */
lv_group_t *emp_display_focus_group(const lv_display_t *display);

/* Makes a group that can replace the group of the display, for example for a dialog. No widget has the focus until the user
 * presses Tab, clicks a widget, or the app calls lv_group_focus_obj. lv_group_get_focused then returns a hidden object of
 * Empennage. Returns NULL if there is no memory. */
lv_group_t *emp_focus_group_create(lv_display_t *display);

/* The widgets of the group lose the focus and get no more keys. LVGL can still read the group, thus Empennage releases it
 * after the current event, or in emp_stop. The widgets then have no group. If the window uses the group, it uses its own
 * group again, as after emp_display_set_focus_group. If the group is NULL or deleted already, the function has no
 * effect. */
void emp_focus_group_delete(lv_group_t *group);

/* Replaces the group. The caller keeps the old group and sets it again later. The widget with the focus in the old group
 * loses its focus state and its focus ring, and gets them back when the old group returns. If this widget is deleted or
 * hidden at that time, no widget has the focus, and Tab continues at its place.
 * Returns EMP_ERROR_INVALID_ARGUMENT if emp_focus_group_create did not make the group, or if the group is deleted. */
emp_result_t emp_display_set_focus_group(lv_display_t *display, lv_group_t *group);

/* After each new press of Escape, this widget gets LV_EVENT_CANCEL, also if no widget has the focus. The widget with the
 * focus gets the key first. If its callback calls this function, no widget gets the event for this press. A held key
 * sends no event. NULL: none. If LVGL deletes the widget, the value is NULL again. */
emp_result_t emp_display_set_cancel_widget(lv_display_t *display, lv_obj_t *widget);

/* After each new press of Enter, this widget gets LV_EVENT_KEY with LV_KEY_ENTER, also if no widget has the focus. The
 * widget with the focus gets the key first. This widget must thus find out if the widget with the focus uses Enter. It
 * gets no event if a callback of the first widget deletes that widget, moves the focus or calls this function. A held key
 * sends no event. NULL: none. If LVGL deletes the widget, the value is NULL again. */
emp_result_t emp_display_set_enter_widget(lv_display_t *display, lv_obj_t *widget);

#endif
