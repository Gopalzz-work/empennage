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
    EMP_INPUT_SCALE,        /* x: the new display scale */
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
    uint64_t contact;   /* identifies one finger */
    uint32_t key;       /* a value of lv_key_t or emp_key_t */
    uint32_t modifiers; /* flags of emp_modifier_t */
    const char *text;   /* UTF-8. Invalid bytes are skipped. */
    bool repeated;      /* EMP_INPUT_KEY and EMP_INPUT_TEXT: the user holds the key. */
    emp_subpixel_t pixel_order; /* EMP_SUBPIXEL_RGB, EMP_SUBPIXEL_BGR, or EMP_SUBPIXEL_OFF for grayscale text */
} emp_input_t;

/* Sends one input event to the widgets of the window. The callbacks of the widgets run before the function returns. */
emp_result_t emp_window_input(emp_window_t *window, const emp_input_t *input);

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

/* The LVGL group whose widgets receive the keyboard input of a display. Each window has its own group, and a component
 * adds its widget to the group of its display. Returns NULL if the display does not belong to a window. */
lv_group_t *emp_display_focus_group(const lv_display_t *display);

/* Replaces the group, for example while a dialog is open. The caller keeps the old group and sets it again later. */
emp_result_t emp_display_set_focus_group(lv_display_t *display, lv_group_t *group);

#endif
