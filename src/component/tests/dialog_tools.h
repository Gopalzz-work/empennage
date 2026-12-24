/* Shared parts of the dialog tests. */

#ifndef DIALOG_TOOLS_H
#define DIALOG_TOOLS_H

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdbool.h>
#include <stdint.h>

/* Returns the number of open dialogs of the selected window. */
uint32_t open_dialogs(void);

/* Returns the visible panel of a dialog. */
lv_obj_t *panel_of(const lv_obj_t *dialog);

/* Returns the component with this accessible name in root, or NULL. */
lv_obj_t *find_component(lv_obj_t *root, const char *name);

/* Returns the label with this text in root, or NULL. */
lv_obj_t *find_label(lv_obj_t *root, const char *text);

/* Clicks a button of the dialog with the mouse. */
void click_dialog_button(lv_obj_t *dialog, const char *text);

/* Clicks at a position with the mouse, in logical pixels. */
void click_at(float x, float y);

/* Presses and releases a key. */
void press(uint32_t key, uint32_t modifiers);

#endif
