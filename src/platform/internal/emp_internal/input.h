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
    EMP_INPUT_TOUCH_CANCEL  /* contact. The system took the finger away, thus the touch is not a click. */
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
} emp_input_t;

/* Sends one input event to the widgets of the window. The callbacks of the widgets run before the function returns. */
emp_result_t emp_window_input(emp_window_t *window, const emp_input_t *input);

/* The LVGL group whose widgets receive the keyboard input of a display. Each window has its own group, and a component
 * adds its widget to the group of its display. Returns NULL if the display does not belong to a window. */
lv_group_t *emp_display_focus_group(const lv_display_t *display);

/* Replaces the group, for example while a dialog is open. The caller keeps the old group and sets it again later. */
emp_result_t emp_display_set_focus_group(lv_display_t *display, lv_group_t *group);

/* After each new press of Escape, this widget gets LV_EVENT_CANCEL, also if no widget has the focus. The widget with the
 * focus gets the key first. If its callback calls this function, no widget gets the event for this press. A held key
 * sends no event. NULL: none. If LVGL deletes the widget, the value is NULL again. */
emp_result_t emp_display_set_cancel_widget(lv_display_t *display, lv_obj_t *widget);

#endif
