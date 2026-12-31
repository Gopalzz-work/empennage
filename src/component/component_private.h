/* The parts that all components share. docs/components.md shows how a component uses them. */

#ifndef EMP_COMPONENT_PRIVATE_H
#define EMP_COMPONENT_PRIVATE_H

#include <empennage/component.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- emp_component.c: create, find and delete a component --- */

/* The facts that are equal for all widgets of one component. Each component has one constant of this type, and its
 * address identifies the component. */
typedef struct emp_component_type {
    const char *name; /* for log messages, for example "button" */
    emp_role_t role;
    bool focusable; /* The keyboard can reach the component, and it shows the focus ring. */
    bool needs_name; /* The log has a warning if a screen reader has no name for the component. */
    size_t data_size; /* the size of the data struct of the component. Its first member is emp_component_t. */
    lv_obj_t *(*create)(lv_obj_t *parent); /* makes the LVGL widget, for example lv_obj_create or lv_slider_create */
    void (*release)(void *data); /* releases the memory that the data owns. NULL: it owns none. */
} emp_component_type_t;

/* The first member of the data of each component */
typedef struct emp_component {
    const emp_component_type_t *type;
    lv_obj_t *label; /* the widget of the visible text, or NULL. See emp_component_set_text. */
    void *user_data; /* for the callbacks of the app */
} emp_component_t;

/* The fields that all descriptors have. A create function copies them from its own descriptor. */
typedef struct emp_component_desc {
    const char *accessible_name;
    void *user_data;
    bool disabled;
} emp_component_desc_t;

/* A create function calls it first. Returns the error of emp_check_ui_call, or EMP_ERROR_INVALID_ARGUMENT if the parent
 * is NULL. */
emp_result_t emp_component_check(const emp_component_type_t *type, const lv_obj_t *parent);

/* Checks an enum of the descriptor, for example a variant. count is the number of its values. field is the name in the
 * log message. */
emp_result_t emp_component_check_enum(const emp_component_type_t *type, const char *field, uint32_t value,
                                      uint32_t count);

/* Checks a number of the descriptor, for example a tab_count. limit is a value of limits.h. Returns
 * EMP_ERROR_LIMIT_REACHED for a larger number. */
emp_result_t emp_component_check_limit(const emp_component_type_t *type, const char *field, uint32_t count, int limit);

/* Sets emp_last_error and returns NULL. */
lv_obj_t *emp_component_fail(emp_result_t error);

/* Makes the widget of the component, without the styles of the LVGL theme, and its data with all values 0. The widget
 * does not scroll. LVGL deletes the data together with the widget. After an error, it calls emp_component_fail. */
lv_obj_t *emp_component_create(const emp_component_type_t *type, lv_obj_t *parent);

/* The last step of a create function: it applies the common fields and puts the widget into the focus group. result is
 * the result of all steps after emp_component_create. After an error, it deletes the widget and calls
 * emp_component_fail. */
lv_obj_t *emp_component_finish(lv_obj_t *widget, const emp_component_desc_t *desc, emp_result_t result);

/* Returns the data of a component. Returns NULL if the widget is not a component of this type, or after an error of
 * emp_check_ui_call. The set and get functions call it first. */
void *emp_component_data(const lv_obj_t *widget, const emp_component_type_t *type);

/* The result of a set function after emp_component_data returned NULL. */
emp_result_t emp_component_data_error(void);

/* One callback of a component */
typedef struct emp_component_event {
    lv_event_cb_t callback;
    uint32_t code; /* a value of lv_event_code_t, also together with LV_EVENT_PREPROCESS */
} emp_component_event_t;

/* Adds the callbacks. For one event, LVGL calls them in the order of the list. data is the user data of each event. */
emp_result_t emp_component_add_events(lv_obj_t *widget, const emp_component_event_t *events, size_t count, void *data);

/* Removes the styles of the LVGL theme from a part of a component. The part does not scroll, and the mouse goes to the
 * component. */
void emp_component_make_part(lv_obj_t *part);

/* Returns the user data of the first event with this callback, or NULL. LVGL has no other place for data, because the
 * user data of a widget belongs to the app. */
void *emp_component_event_data(const lv_obj_t *widget, lv_event_cb_t callback);

/* --- emp_component_text.c: texts --- */

/* Copies a text. NULL is an empty text. Returns NULL if there is no memory. The caller releases the copy with
 * emp_free. */
char *emp_component_copy_text(const char *text);

/* Sets the visible text of a component and updates its accessible name. component is the data from
 * emp_component_data. The text is a child of the widget and inherits its text fields. For NULL or an empty text, there is
 * no child, thus it uses no space. The function copies the text. */
emp_result_t emp_component_set_text(lv_obj_t *widget, emp_component_t *component, const char *text);

/* Adds a label for a text that is not the visible text of the component, for example the text of a dialog. style can be
 * NULL. */
emp_result_t emp_component_add_label(lv_obj_t *parent, const char *text, const emp_style_t *style);

/* LVGL deletes the widget with its label. The label must not write into the data after this call. Only
 * emp_component.c calls it. */
void emp_component_release_text(const emp_component_t *component);

/* --- emp_component_style.c: styles --- */

/* Applies the styles of a component in their order, and then the style of the app, which can be NULL. A focusable
 * component gets emp_focus_ring first. */
emp_result_t emp_component_set_styles(lv_obj_t *widget, const emp_component_type_t *type,
                                      const emp_style_t *const *styles, size_t count, const emp_style_t *app_style);

/* LVGL cuts the children of a widget at its edge. After this call, a child at the edge shows its full focus ring. Do not
 * call it for a widget that scrolls: its content would also be visible outside of the edge. */
emp_result_t emp_component_show_child_rings(lv_obj_t *widget);

/* The focus ring. A component with a ring on a different widget applies it there itself. */
extern const emp_style_t emp_focus_ring;

/* Sizes in spacing steps. A button, a text input and a select with the same emp_size_t have the same height, thus they
 * are equal in a row. */
#define EMP_COMPONENT_HEIGHT_SM 8.0f
#define EMP_COMPONENT_HEIGHT_MD 9.0f
#define EMP_COMPONENT_HEIGHT_LG 11.0f

/* The smallest target for a finger or a mouse: 24 logical pixels (WCAG 2.2, success criterion 2.5.8). It is the minimum
 * for each side of each widget that reacts to a click. */
#define EMP_TARGET_MIN 6.0f

enum { EMP_SIZE_COUNT = EMP_SIZE_LG + 1 };

/* --- emp_component_focus.c: the focus group of the window or of the dialog --- */

/* Puts the widget at the end of the Tab order of its window. In an overlay, for example a dialog, it is the Tab order of
 * the overlay. Only the place of the widget in the widget tree counts, and not which dialog is open now. When the
 * keyboard moves the focus to the widget, its parents scroll until it is visible. */
emp_result_t emp_component_join_focus(lv_obj_t *widget);

/* --- emp_component_click.c: clicks --- */

/* Calls the callback for LV_EVENT_CLICKED: a click with the mouse, a touch, Enter, or a new press of Space. The user data
 * of the event is data. A held Space key is one click. A press that ends outside of the widget is no click.
 * The callback can delete the widget, thus nothing can use the widget or its data after a callback of the app. */
emp_result_t emp_component_on_click(lv_obj_t *widget, lv_event_cb_t callback, void *data);

/* --- emp_accessibility.c: role and name --- */

/* As emp_accessibility_set. If name is NULL, the name is the visible text of the component, also after a change. */
emp_result_t emp_accessibility_start(lv_obj_t *widget, emp_role_t role, const char *name, const char *text);

/* The visible text changed. It has no effect if the widget has its own name. */
emp_result_t emp_accessibility_follow_text(lv_obj_t *widget, const char *text);

#endif
