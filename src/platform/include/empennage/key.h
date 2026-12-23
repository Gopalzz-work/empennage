/* Keys that LVGL does not have. */

#ifndef EMPENNAGE_KEY_H
#define EMPENNAGE_KEY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The focused widget receives LV_EVENT_KEY for each key. The code is one of these:
 * - a value of lv_key_t. Tab is LV_KEY_NEXT, and Shift+Tab is LV_KEY_PREV.
 * - a Unicode character that the user typed. Space is a character.
 * - a value below. These are above the last Unicode character (0x10FFFF), thus an LVGL text area ignores them. */
typedef enum emp_key {
    EMP_KEY_PAGE_UP = 0x110000,
    EMP_KEY_PAGE_DOWN,
    EMP_KEY_COPY, /* Ctrl+C */
    EMP_KEY_CUT,  /* Ctrl+X */
    EMP_KEY_PASTE, /* Ctrl+V */
    EMP_KEY_SELECT_ALL, /* Ctrl+A */
    EMP_KEY_F1 = 0x110100, /* EMP_KEY_F1 + 1 is F2, and so on. */
    EMP_KEY_F12 = EMP_KEY_F1 + 11
} emp_key_t;

/* Flags. More than one can be set. */
typedef enum emp_modifier {
    EMP_MODIFIER_SHIFT = 1,
    EMP_MODIFIER_CONTROL = 2,
    EMP_MODIFIER_ALT = 4
} emp_modifier_t;

/* Returns the emp_modifier_t flags of the keys that the user holds at the current input event. A text input uses it
 * for Shift and the arrow keys. */
uint32_t emp_key_modifiers(void);

#ifdef __cplusplus
}
#endif

#endif
