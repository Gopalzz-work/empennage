/* The walk through the widgets of the app, and the search by role and name. */

#include "mcp_private.h"

#include <emp_internal/component_value.h>
#include <empennage/component.h>

#include <stdio.h>
#include <string.h>

static const char *const role_names[] = {
    [EMP_ROLE_NONE] = NULL,         [EMP_ROLE_TEXT] = "label",         [EMP_ROLE_BUTTON] = "button",
    [EMP_ROLE_TEXT_INPUT] = "text_input", [EMP_ROLE_CHECKBOX] = "checkbox", [EMP_ROLE_SWITCH] = "switch",
    [EMP_ROLE_SLIDER] = "slider",   [EMP_ROLE_SELECT] = "select",      [EMP_ROLE_TABS] = "tabs",
    [EMP_ROLE_DIALOG] = "dialog",   [EMP_ROLE_TABLE] = "table",
};
enum { ROLE_COUNT = sizeof(role_names) / sizeof(role_names[0]) };

const char *emp_mcp_role_name(emp_role_t role)
{
    return role_names[role];
}

/* --- What a widget shows --- */

/* A label of LVGL with a text and without a role */
static bool is_plain_text(const lv_obj_t *widget)
{
    return emp_accessibility_role(widget) == EMP_ROLE_NONE && lv_obj_check_type(widget, &lv_label_class) &&
           lv_label_get_text(widget)[0] != '\0';
}

emp_role_t emp_mcp_role_of(const lv_obj_t *widget)
{
    return is_plain_text(widget) ? EMP_ROLE_TEXT : emp_accessibility_role(widget);
}

const char *emp_mcp_name_of(const lv_obj_t *widget)
{
    return is_plain_text(widget) ? lv_label_get_text(widget) : emp_accessibility_name(widget);
}

bool emp_mcp_is_hidden(const lv_obj_t *widget)
{
    while (widget != NULL && !lv_obj_is_hidden(widget)) {
        widget = lv_obj_get_parent(widget);
    }
    return widget != NULL;
}

/* Returns the next component or widget with a role around the widget, or NULL. */
static const lv_obj_t *owner_of(const lv_obj_t *widget)
{
    const lv_obj_t *owner = lv_obj_get_parent(widget);
    while (owner != NULL && emp_accessibility_role(owner) == EMP_ROLE_NONE && emp_component_role(owner) == EMP_ROLE_NONE) {
        owner = lv_obj_get_parent(owner);
    }
    return owner;
}

/* A plain text is an inner part if it repeats the name of its owner, or if it is in a component. The titles of tabs and the
 * text of a dialog are not inner parts, because nothing else shows them. */
static bool is_inner_part(const lv_obj_t *text)
{
    const lv_obj_t *owner = owner_of(text);
    if (owner == NULL) {
        return false;
    }
    const emp_role_t component = emp_component_role(owner);
    return strcmp(lv_label_get_text(text), emp_accessibility_name(owner)) == 0 ||
           (component != EMP_ROLE_NONE && component != EMP_ROLE_TABS && component != EMP_ROLE_DIALOG);
}

/* --- Search --- */

static bool fits(const emp_mcp_search_t *search, const lv_obj_t *widget)
{
    if (!search->has_all && (emp_mcp_role_of(widget) == EMP_ROLE_NONE || (is_plain_text(widget) && is_inner_part(widget)))) {
        return false;
    }
    return (search->role == EMP_ROLE_NONE || emp_mcp_role_of(widget) == search->role) &&
           (!search->has_name || strcmp(emp_mcp_name_of(widget), search->name) == 0);
}

/* Returns the next widget in the order of the tree, or NULL after the last one in root. */
static lv_obj_t *next_in(const lv_obj_t *root, lv_obj_t *widget)
{
    if (lv_obj_get_child_count(widget) > 0U) {
        return lv_obj_get_child(widget, 0);
    }
    while (widget != root) {
        lv_obj_t *parent = lv_obj_get_parent(widget);
        const int32_t next = lv_obj_get_index(widget) + 1;
        if (next < (int32_t)lv_obj_get_child_count(parent)) {
            return lv_obj_get_child(parent, next);
        }
        widget = parent;
    }
    return NULL;
}

/* Returns the root of the first window if root is NULL. Dialogs and open lists are on the top layer. The inspector is on the
 * system layer, and it is not a part of the app. */
static lv_obj_t *next_root(const lv_obj_t *root)
{
    lv_display_t *display = root != NULL ? lv_obj_get_display(root) : NULL;
    if (display != NULL && root != lv_display_get_layer_top(display) &&
        lv_obj_get_child_count(lv_display_get_layer_top(display)) > 0U) {
        return lv_display_get_layer_top(display);
    }
    display = lv_display_get_next(display);
    return display != NULL ? lv_display_get_screen_active(display) : NULL;
}

static lv_obj_t *next_widget(lv_obj_t *root, lv_obj_t *widget)
{
    if (widget == NULL) {
        return root != NULL ? root : next_root(NULL);
    }
    const lv_obj_t *top = root != NULL ? root : lv_obj_get_screen(widget);
    lv_obj_t *next = next_in(top, widget);
    return next == NULL && root == NULL ? next_root(top) : next;
}

lv_obj_t *emp_mcp_find_widget(const emp_mcp_search_t *search, lv_obj_t *root, lv_obj_t *after)
{
    lv_obj_t *widget = next_widget(root, after);
    while (widget != NULL && !fits(search, widget)) {
        widget = next_widget(root, widget);
    }
    return widget;
}

/* --- Arguments --- */

static bool read_role(emp_mcp_call_t *call, emp_role_t *role)
{
    char name[32];
    emp_json_t value;
    if (!emp_mcp_find(call, "role", &value)) {
        return true;
    }
    if (!emp_mcp_read_text(call, "role", name, sizeof(name))) {
        return false;
    }
    char roles[160] = "";
    size_t length = 0;
    for (size_t i = EMP_ROLE_NONE + 1; i < ROLE_COUNT; i++) {
        if (strcmp(role_names[i], name) == 0) {
            *role = (emp_role_t)i;
            return true;
        }
        const int count = snprintf(roles + length, sizeof(roles) - length, "%s%s", length > 0U ? ", " : "", role_names[i]);
        length += count > 0 && (size_t)count < sizeof(roles) - length ? (size_t)count : 0U;
    }
    return emp_mcp_fail(call, "There is no role \"%s\". The roles are: %s.", name, roles);
}

bool emp_mcp_read_search(emp_mcp_call_t *call, emp_mcp_search_t *search)
{
    emp_json_t value;
    *search = (emp_mcp_search_t){.has_name = emp_mcp_find(call, "name", &value)};
    return read_role(call, &search->role) && emp_mcp_read_text(call, "name", search->name, sizeof(search->name));
}
