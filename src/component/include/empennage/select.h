/* The select component: one value from a list that opens above the UI. */

#ifndef EMPENNAGE_SELECT_H
#define EMPENNAGE_SELECT_H

#include <empennage/component.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emp_select_desc {
    /* The texts of the items. The component copies them. An item has one line: a line feed or a tab becomes a space, and a
     * text that is too long ends with dots. NULL is an empty text. */
    const char *const *items;
    uint32_t item_count; /* EMP_SELECT_ITEMS_MAX or less. 0: the list does not open. */
    uint32_t selected;       /* the first selected item. The component ignores it if placeholder is set. */
    const char *placeholder; /* If it is set, no item is selected at the start, and the component shows this text. */
    emp_size_t size;
    bool disabled;

    /* The user selected a different item. The list is closed already. */
    void (*on_change)(lv_obj_t *select, uint32_t index, void *user_data);

    const emp_style_t *style; /* for the closed component. See emp_select_create for the open list. */
    const char *accessible_name;
    void *user_data;
} emp_select_desc_t;

/* Makes a select component. component.h has the rules for all create functions.
 *
 * The closed component opens its list after a click, a touch, Enter, Space, the up arrow key or the down arrow key. In the
 * open list:
 * - The arrow keys, Home, End, Page Up and Page Down move the ring. Enter and Space select the item with the ring.
 * - A letter moves the ring to the next item that starts with it. More letters in a short time (1 second after each
 *   letter) search for a longer start of the text. The same letter again goes to the next item. Upper and lower case are
 *   equal for Latin letters. Space is not a part of the search.
 * - Escape, Tab, Shift+Tab and a click beside the list close it without a change. The focus returns to the component. Tab
 *   does not go to the next component: the user presses it again.
 * - The list also closes if the app disables or hides the component, or shows a different screen.
 *
 * The open list has the font fields of the component, and it follows .font, .text_size, .weight, .leading, .tracking and
 * .decoration of style. The other fields of style have no effect on it. To change its colors, change the tokens of the
 * theme: EMP_POPOVER, EMP_POPOVER_FOREGROUND and EMP_BORDER for the list, EMP_ACCENT for the item below the mouse, EMP_RING
 * for the ring and EMP_PRIMARY for the check mark. */
lv_obj_t *emp_select_create(lv_obj_t *parent, const emp_select_desc_t *desc);

/* EMP_NO_INDEX removes the selection, and the component shows the placeholder. If the list is open, it stays open: the check
 * mark moves, but the ring does not. */
emp_result_t emp_select_set_selected(lv_obj_t *select, uint32_t index);

/* Returns EMP_NO_INDEX if no item is selected. */
uint32_t emp_select_selected(const lv_obj_t *select);

#ifdef __cplusplus
}
#endif

#endif
