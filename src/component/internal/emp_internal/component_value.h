/* The facts of a component that no public header has. The MCP server shows them to a coding agent. */

#ifndef EMP_INTERNAL_COMPONENT_VALUE_H
#define EMP_INTERNAL_COMPONENT_VALUE_H

#include <empennage/component.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

/* Returns the role with which Empennage made the component, thus the role selects the get function that works for it.
 * emp_accessibility_role returns the role that a screen reader sees: an app can change it, and can give it to its own
 * widgets. Returns EMP_ROLE_NONE for a widget that is not a component. */
emp_role_t emp_component_role(const lv_obj_t *widget);

/* A widget that is a different component gives an error in the log, and false, 0 or an empty text. */

bool emp_text_input_is_read_only(const lv_obj_t *input);
bool emp_text_input_has_error(const lv_obj_t *input);

/* The text of the selected item, or an empty text if no item is selected. The pointer is valid until the component
 * changes. */
const char *emp_select_selected_text(const lv_obj_t *select);

/* The text that the selected tab shows. It is empty if there are no tabs, or if the app deleted the widget of the tab. The
 * pointer is valid until the text changes. */
const char *emp_tabs_selected_text(const lv_obj_t *tabs);

uint32_t emp_table_row_count(const lv_obj_t *table);

/* Returns the newest dialog or open list of the window. It gets all input, and all widgets that are not in it get none. NULL:
 * there is none. emp_component_role returns EMP_ROLE_DIALOG for a dialog. */
lv_obj_t *emp_component_overlay(const lv_display_t *display);

#endif
