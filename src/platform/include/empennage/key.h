/* Keys that LVGL does not have. */

#ifndef EMPENNAGE_KEY_H
#define EMPENNAGE_KEY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The focused widget receives LV_EVENT_KEY for each key. The code is one of these:
 * - a value of lv_key_t. Tab is LV_KEY_NEXT, and Shift+Tab is LV_KEY_PREV.
 * - a character that the user typed, in the form that LVGL uses: its UTF-8 bytes in one number, with the first byte in
 *   the lowest 8 bits. An ASCII character has its usual value, for example 'a'. Space is a character.
 * - a value below. The lowest 8 bits are 0, thus an LVGL text area inserts no character for it. */
typedef enum emp_key {
    EMP_KEY_PAGE_UP = 0x110000,
    EMP_KEY_PAGE_DOWN = 0x110100,
    EMP_KEY_COPY = 0x110200,       /* Ctrl+C */
    EMP_KEY_CUT = 0x110300,        /* Ctrl+X */
    EMP_KEY_PASTE = 0x110400,      /* Ctrl+V */
    EMP_KEY_SELECT_ALL = 0x110500, /* Ctrl+A */
    EMP_KEY_F1 = 0x120000,         /* EMP_KEY_F1 + 0x100 is F2, and so on. */
    EMP_KEY_F12 = EMP_KEY_F1 + 11 * 0x100
} emp_key_t;

/* Flags. More than one can be set. */
typedef enum emp_modifier {
    EMP_MODIFIER_SHIFT = 1,
    EMP_MODIFIER_CONTROL = 2,
    EMP_MODIFIER_ALT = 4
} emp_modifier_t;

/* Returns the emp_modifier_t flags of the keys that the user holds at the current input event. A text input uses it
 * for Shift and the arrow keys. On a different thread than the UI thread, it returns 0. */
uint32_t emp_key_modifiers(void);

/* Returns true if the current key or character comes from a key that the user holds, and not from a new press. A held key
 * must move a slider again, but it must not click a button again. On a different thread than the UI thread, it returns false. */
bool emp_key_is_repeated(void);

#ifdef __cplusplus
}
#endif

#endif
