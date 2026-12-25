/* The tool create_widget. */

#include "mcp_private.h"

#include <empennage/button.h>
#include <empennage/checkbox.h>
#include <empennage/component.h>
#include <empennage/dialog.h>
#include <empennage/label.h>
#include <empennage/select.h>
#include <empennage/slider.h>
#include <empennage/switch.h>
#include <empennage/table.h>
#include <empennage/tabs.h>
#include <empennage/text_input.h>

#include <stdio.h>
#include <string.h>

enum { ITEMS_MAX = 32, ITEM_SIZE = 128, TEXT_SIZE = 1024, NAME_SIZE = 48, ROWS_MAX = 1000 };

/* The arguments of the call. An argument that is missing has the value 0. */
typedef struct options {
    char text[TEXT_SIZE];
    char placeholder[TEXT_SIZE];
    char texts[ITEMS_MAX][ITEM_SIZE];
    const char *items[ITEMS_MAX];
    uint32_t item_count;
    int variant;
    emp_size_t size;
    uint32_t value;
    bool checked;
    bool disabled;
} options_t;

/* --- One function for each type --- */

static lv_obj_t *create_container(lv_obj_t *parent, const options_t *options)
{
    (void)options;
    lv_obj_t *container = lv_obj_create(parent);
    if (container != NULL) {
        lv_obj_remove_style_all(container);
        lv_obj_set_scrollable(container, false);
    }
    return container;
}

static lv_obj_t *create_label(lv_obj_t *parent, const options_t *options)
{
    return emp_label_create(parent, &(emp_label_desc_t){.text = options->text,
                                                       .variant = (emp_label_variant_t)options->variant});
}

static lv_obj_t *create_button(lv_obj_t *parent, const options_t *options)
{
    return emp_button_create(parent, &(emp_button_desc_t){.text = options->text,
                                                         .variant = (emp_button_variant_t)options->variant,
                                                         .size = options->size,
                                                         .disabled = options->disabled});
}

static lv_obj_t *create_checkbox(lv_obj_t *parent, const options_t *options)
{
    return emp_checkbox_create(parent, &(emp_checkbox_desc_t){.text = options->text,
                                                             .size = options->size,
                                                             .checked = options->checked,
                                                             .disabled = options->disabled});
}

static lv_obj_t *create_switch(lv_obj_t *parent, const options_t *options)
{
    return emp_switch_create(parent, &(emp_switch_desc_t){.text = options->text,
                                                         .size = options->size,
                                                         .on = options->checked,
                                                         .disabled = options->disabled});
}

static lv_obj_t *create_slider(lv_obj_t *parent, const options_t *options)
{
    return emp_slider_create(parent, &(emp_slider_desc_t){.value = options->value,
                                                         .size = options->size,
                                                         .disabled = options->disabled,
                                                         .accessible_name = "preview"});
}

static lv_obj_t *create_select(lv_obj_t *parent, const options_t *options)
{
    return emp_select_create(
        parent, &(emp_select_desc_t){.items = options->items,
                                     .item_count = options->item_count,
                                     .selected = options->value,
                                     .placeholder = options->placeholder[0] != '\0' ? options->placeholder : NULL,
                                     .size = options->size,
                                     .disabled = options->disabled,
                                     .accessible_name = "preview"});
}

static lv_obj_t *create_tabs(lv_obj_t *parent, const options_t *options)
{
    emp_tab_t tabs[ITEMS_MAX] = {{0}};
    for (uint32_t i = 0; i < options->item_count; i++) {
        tabs[i].text = options->items[i];
    }
    return emp_tabs_create(parent, &(emp_tabs_desc_t){.tabs = tabs,
                                                     .tab_count = options->item_count,
                                                     .selected = options->value,
                                                     .variant = (emp_tabs_variant_t)options->variant,
                                                     .size = options->size,
                                                     .accessible_name = "preview"});
}

static lv_obj_t *create_text_input(lv_obj_t *parent, const options_t *options)
{
    return emp_text_input_create(parent, &(emp_text_input_desc_t){.text = options->text,
                                                                 .placeholder = options->placeholder,
                                                                 .size = options->size,
                                                                 .disabled = options->disabled,
                                                                 .accessible_name = "preview"});
}

/* The preview has no data, thus each cell shows its place. */
static void write_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    (void)table;
    (void)user_data;
    (void)snprintf(text, size, "Row %u, %u", (unsigned int)row + 1U, (unsigned int)column + 1U);
}

static lv_obj_t *create_table(lv_obj_t *parent, const options_t *options)
{
    emp_table_column_t columns[ITEMS_MAX] = {{0}};
    for (uint32_t i = 0; i < options->item_count; i++) {
        columns[i].title = options->items[i];
    }
    return emp_table_create(parent, &(emp_table_desc_t){.columns = columns,
                                                       .column_count = options->item_count,
                                                       .row_count = options->value,
                                                       .size = options->size,
                                                       .get_cell = write_cell,
                                                       .accessible_name = "preview"});
}

typedef struct type {
    const char *name;
    lv_obj_t *(*create)(lv_obj_t *parent, const options_t *options);
    const char *variant_prefix; /* NULL: the type has no variants. */
    uint32_t value_max;
} type_t;

static const type_t types[] = {
    {"container", create_container, NULL, 0},
    {"label", create_label, "EMP_LABEL_", 0},
    {"button", create_button, "EMP_BUTTON_", 0},
    {"checkbox", create_checkbox, NULL, 0},
    {"switch", create_switch, NULL, 0},
    {"slider", create_slider, NULL, 100},
    {"select", create_select, NULL, ITEMS_MAX - 1},
    {"tabs", create_tabs, "EMP_TABS_", ITEMS_MAX - 1},
    {"text_input", create_text_input, NULL, 0},
    {"table", create_table, NULL, ROWS_MAX},
};

/* --- Arguments --- */

typedef struct number_name {
    const char *name;
    int number;
} number_name_t;

static const number_name_t names[] = {
    {"EMP_BUTTON_PRIMARY", EMP_BUTTON_PRIMARY}, {"EMP_BUTTON_SECONDARY", EMP_BUTTON_SECONDARY},
    {"EMP_BUTTON_OUTLINE", EMP_BUTTON_OUTLINE}, {"EMP_BUTTON_GHOST", EMP_BUTTON_GHOST},
    {"EMP_BUTTON_DANGER", EMP_BUTTON_DANGER},   {"EMP_LABEL_BODY", EMP_LABEL_BODY},
    {"EMP_LABEL_TITLE", EMP_LABEL_TITLE},       {"EMP_LABEL_HEADING", EMP_LABEL_HEADING},
    {"EMP_LABEL_CAPTION", EMP_LABEL_CAPTION},   {"EMP_LABEL_MUTED", EMP_LABEL_MUTED},
    {"EMP_TABS_UNDERLINE", EMP_TABS_UNDERLINE}, {"EMP_TABS_PILL", EMP_TABS_PILL},
    {"EMP_SIZE_SM", EMP_SIZE_SM},               {"EMP_SIZE_MD", EMP_SIZE_MD},
    {"EMP_SIZE_LG", EMP_SIZE_LG},
};

/* Reads a name of C that starts with the prefix. Without the argument, the number is 0. */
static bool read_name(emp_mcp_call_t *call, const char *argument, const char *prefix, int *number)
{
    char name[NAME_SIZE];
    *number = 0;
    if (!emp_mcp_read_text(call, argument, name, sizeof(name))) {
        return false;
    }
    if (name[0] == '\0') {
        return true;
    }
    for (size_t i = 0; prefix != NULL && i < sizeof(names) / sizeof(names[0]); i++) {
        if (strcmp(names[i].name, name) == 0 && strncmp(name, prefix, strlen(prefix)) == 0) {
            *number = names[i].number;
            return true;
        }
    }
    return emp_mcp_fail(call, "The widget does not have the %s \"%s\".", argument, name);
}

static bool read_items(emp_mcp_call_t *call, options_t *options)
{
    emp_json_t json;
    if (!emp_mcp_find(call, "items", &json)) {
        return true;
    }
    while (emp_json_next(&json) && json.kind != EMP_JSON_ARRAY_END) {
        if (options->item_count == ITEMS_MAX) {
            return emp_mcp_fail(call, "The argument \"items\" has more than %d texts.", (int)ITEMS_MAX);
        }
        char *text = options->texts[options->item_count];
        if (json.kind != EMP_JSON_STRING || !emp_json_copy_text(&json, json.start, text, ITEM_SIZE)) {
            return emp_mcp_fail(call, "Each item must be a text with less than %d bytes.", (int)ITEM_SIZE);
        }
        options->items[options->item_count] = text;
        options->item_count++;
    }
    return true;
}

static bool read_options(emp_mcp_call_t *call, const type_t *type, options_t *options)
{
    int size = 0;
    const double value = emp_mcp_read_number(call, "value", 0.0);
    if (!(value >= 0.0) || value > (double)type->value_max) {
        return emp_mcp_fail(call, "The argument \"value\" of a %s must be from 0 to %u.", type->name,
                            (unsigned int)type->value_max);
    }
    options->value = (uint32_t)value;
    options->checked = emp_mcp_read_bool(call, "checked");
    options->disabled = emp_mcp_read_bool(call, "disabled");
    if (!emp_mcp_read_text(call, "text", options->text, sizeof(options->text)) ||
        !emp_mcp_read_text(call, "placeholder", options->placeholder, sizeof(options->placeholder)) ||
        !read_name(call, "variant", type->variant_prefix, &options->variant) ||
        !read_name(call, "size", "EMP_SIZE_", &size) || !read_items(call, options)) {
        return false;
    }
    options->size = (emp_size_t)size;
    return true;
}

static const type_t *read_type(emp_mcp_call_t *call)
{
    char name[NAME_SIZE];
    if (!emp_mcp_read_text(call, "type", name, sizeof(name))) {
        return NULL;
    }
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        if (strcmp(types[i].name, name) == 0) {
            return &types[i];
        }
    }
    (void)emp_mcp_fail(call, "There is no type \"%s\". The description of the tool lists the types.", name);
    return NULL;
}

/* Returns true if the place is the panel of a tab or the content of a dialog. */
static bool is_content(const lv_obj_t *component, const lv_obj_t *place)
{
    if (emp_accessibility_role(component) == EMP_ROLE_DIALOG) {
        return emp_dialog_content(component) == place;
    }
    bool is_panel = false;
    for (uint32_t i = 0; emp_accessibility_role(component) == EMP_ROLE_TABS && i < EMP_TABS_MAX && !is_panel; i++) {
        const lv_obj_t *panel = emp_tabs_panel(component, i);
        is_panel = panel != NULL && panel == place;
        if (panel == NULL) {
            break;
        }
    }
    return is_panel;
}

/* Returns true if a new child of the parent has a place in the component around it. */
static bool has_place_in(const lv_obj_t *component, const lv_obj_t *parent)
{
    for (const lv_obj_t *place = parent; place != component; place = lv_obj_get_parent(place)) {
        if (is_content(component, place)) {
            return true;
        }
    }
    return parent == component && emp_accessibility_role(component) == EMP_ROLE_BUTTON;
}

/* A component expects its own widgets at their places, for example the text of a list item. Thus a new widget can be in a
 * plain widget, in a button, in the panel of a tab and in the content of a dialog. */
static bool accepts_children(const lv_obj_t *parent)
{
    const lv_obj_t *root = parent;
    bool is_in_dialog = false;
    for (const lv_obj_t *widget = parent; widget != NULL; widget = lv_obj_get_parent(widget)) {
        const emp_role_t role = emp_accessibility_role(widget);
        if (role != EMP_ROLE_NONE && !has_place_in(widget, parent)) {
            return false;
        }
        is_in_dialog = is_in_dialog || role == EMP_ROLE_DIALOG;
        root = widget;
    }
    /* The open list of a select is on the top layer, and it has no role. */
    return is_in_dialog || root != lv_display_get_layer_top(lv_obj_get_display(parent));
}

void emp_mcp_create_widget(emp_mcp_call_t *call)
{
    const type_t *type = read_type(call);
    lv_obj_t *parent = emp_mcp_read_widget(call, "parent");
    options_t options = {.text = ""};
    if (type == NULL || parent == NULL || !read_options(call, type, &options)) {
        return;
    }
    if (!accepts_children(parent)) {
        (void)emp_mcp_fail(call, "The parent is a part of a component. Use a container, a button, the panel of a tab or the "
                                 "content of a dialog.");
        return;
    }
    const uint32_t count = lv_obj_get_child_count(parent);
    const double index = emp_mcp_read_number(call, "index", count);
    if (!(index >= 0.0) || index > (double)count) {
        (void)emp_mcp_fail(call, "The argument \"index\" must be from 0 to %u.", (unsigned int)count);
        return;
    }
    lv_obj_t *widget = type->create(parent, &options);
    if (widget == NULL) {
        (void)emp_mcp_fail(call, "The app cannot make the widget: %s", emp_result_text(emp_last_error()));
        return;
    }
    const uint32_t number = emp_mcp_number_of(widget);
    if (number == 0U) {
        lv_obj_delete(widget);
        (void)emp_mcp_fail(call, "There is no memory for the widget.");
        return;
    }
    lv_obj_move_to_index(widget, (int32_t)index);
    /* A callback of the app for its container can delete the widget. */
    if (emp_mcp_widget_of(number) != NULL && emp_mcp_preview_add_widget(call, widget) &&
        emp_mcp_preview_apply(call, widget)) {
        emp_mcp_write_description(call, number);
    } else if (emp_mcp_widget_of(number) != NULL) {
        lv_obj_delete(widget);
    } else {
        (void)emp_mcp_fail(call, "The app deleted the new widget.");
    }
}
