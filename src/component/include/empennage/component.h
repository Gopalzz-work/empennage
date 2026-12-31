/* What all components have in common. */

#ifndef EMPENNAGE_COMPONENT_H
#define EMPENNAGE_COMPONENT_H

#include <empennage/core.h>
#include <empennage/style.h>
#include <lvgl.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Each component has one create function: emp_<component>_create(parent, desc).
 * - It returns the LVGL object of the component, or NULL after an error. emp_last_error then returns the reason, for
 *   example EMP_ERROR_INVALID_ARGUMENT, and the log has the details.
 * - desc can be a compound literal: the function copies the texts and the style. A field with the value 0 has its
 *   default. NULL is a descriptor with all values 0.
 * - LVGL deletes the component together with its parent. To delete it earlier, use lv_obj_delete. The app can do this in
 *   each callback. In a callback for LV_EVENT_DELETE, the functions of the component do not work any more: do not call
 *   them there.
 * - A set function changes the value but does not call the callback of the app. It returns
 *   EMP_ERROR_INVALID_ARGUMENT if the object is a different component. A get function then returns 0, and a
 *   function that returns an index gives EMP_NO_INDEX.
 * - To disable or enable a component, use lv_obj_set_state with LV_STATE_DISABLED.
 *
 * All descriptors have these fields:
 * - style is stronger than the style of the component. It can be NULL.
 * - accessible_name is the name for a screen reader. NULL: the visible text of the component, also after a change. If
 *   there is no visible text, the log has a warning.
 * - user_data goes to the callbacks. Empennage does not use it. */

/* The value of an index that is not set, for example if no item is selected. */
#define EMP_NO_INDEX UINT32_MAX

typedef enum emp_size {
    EMP_SIZE_MD = 0,
    EMP_SIZE_SM,
    EMP_SIZE_LG
} emp_size_t;

/* The purpose of a widget. Version 1 stores it, but has no screen reader support. */
typedef enum emp_role {
    EMP_ROLE_NONE = 0,
    EMP_ROLE_TEXT,
    EMP_ROLE_BUTTON,
    EMP_ROLE_TEXT_INPUT,
    EMP_ROLE_CHECKBOX,
    EMP_ROLE_SWITCH,
    EMP_ROLE_SLIDER,
    EMP_ROLE_SELECT,
    EMP_ROLE_TABS,
    EMP_ROLE_DIALOG,
    EMP_ROLE_TABLE
} emp_role_t;

/* Stores the role and the name of a widget. The function copies the name. The create functions call it, and an app can
 * call it for its own widgets. */
emp_result_t emp_accessibility_set(lv_obj_t *widget, emp_role_t role, const char *name);

/* Returns EMP_ROLE_NONE for a widget without a role. */
emp_role_t emp_accessibility_role(const lv_obj_t *widget);

/* The name of a component is accessible_name of its descriptor. If this is NULL, it is the visible text, for example the
 * text of a label. Returns an empty text for a widget without a name. The pointer is valid until the name changes or LVGL
 * deletes the widget. */
const char *emp_accessibility_name(const lv_obj_t *widget);

/* Puts a widget that is not a component of Empennage, for example an LVGL button, at the end of the Tab order of its
 * window or its dialog. The components do this themselves. If lv_obj_set_parent then moves the widget to a different
 * window or dialog, it stays in the old Tab order: this is not supported. */
emp_result_t emp_focus_join(lv_obj_t *widget);

#ifdef __cplusplus
}
#endif

#endif
