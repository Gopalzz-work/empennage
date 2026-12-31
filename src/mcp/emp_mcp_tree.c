/* The tools that list the widgets and the theme. */

#include "mcp_private.h"

#include <emp_internal/inspector.h>
#include <emp_internal/style.h>
#include <empennage/component.h>
#include <empennage/display.h>
#include <empennage/theme.h>

#include <stdio.h>
#include <string.h>

enum { WIDGETS_MAX = 500 }; /* in one result */

/* --- Widget tree --- */

/* Returns the next widget in the order of the tree, or NULL after the last one in root. */
static lv_obj_t *next_widget(const lv_obj_t *root, lv_obj_t *widget)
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

static void write_length(emp_json_writer_t *json, const char *key, int32_t display_pixels, float scale)
{
    emp_json_write_key(json, key);
    emp_json_write_number(json, (double)((float)display_pixels / scale));
}

static void write_states(emp_json_writer_t *json, const lv_obj_t *widget, const emp_mcp_value_t *value)
{
    static const struct {
        lv_state_t state;
        const char *name;
    } names[] = {
        {LV_STATE_HOVERED, "hover"},     {LV_STATE_FOCUS_KEY, "focus"}, {LV_STATE_PRESSED, "pressed"},
        {LV_STATE_DISABLED, "disabled"}, {LV_STATE_CHECKED, "checked"},
    };
    const unsigned int states = (unsigned int)lv_obj_get_state(widget);
    emp_json_write_key(json, "states");
    emp_json_write_array(json);
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if ((states & (unsigned int)names[i].state) != 0U) {
            emp_json_write_text(json, names[i].name);
        }
    }
    if (value->is_read_only) {
        emp_json_write_text(json, "read_only");
    }
    if (value->has_error) {
        emp_json_write_text(json, "error");
    }
    emp_json_write_array_end(json);
}

static void write_styles(emp_json_writer_t *json, const lv_obj_t *widget)
{
    const char *names[EMP_STYLES_MAX];
    size_t count = 0;
    if (emp_style_names(widget, LV_PART_MAIN, names, &count) != EMP_OK) {
        count = 0;
    }
    emp_json_write_key(json, "styles");
    emp_json_write_array(json);
    for (size_t i = 0; i < count; i++) {
        emp_json_write_text(json, names[i]);
    }
    emp_json_write_array_end(json);
}

static void write_texts(emp_json_writer_t *json, const lv_obj_t *widget)
{
    static const char *const role_names[] = {
        [EMP_ROLE_NONE] = NULL,         [EMP_ROLE_TEXT] = "label",         [EMP_ROLE_BUTTON] = "button",
        [EMP_ROLE_TEXT_INPUT] = "text_input", [EMP_ROLE_CHECKBOX] = "checkbox", [EMP_ROLE_SWITCH] = "switch",
        [EMP_ROLE_SLIDER] = "slider",   [EMP_ROLE_SELECT] = "select",      [EMP_ROLE_TABS] = "tabs",
        [EMP_ROLE_DIALOG] = "dialog",   [EMP_ROLE_TABLE] = "table",
    };
    const emp_role_t role = emp_accessibility_role(widget);
    if (role != EMP_ROLE_NONE) {
        emp_json_write_key(json, "component");
        emp_json_write_text(json, role_names[role]);
        emp_json_write_key(json, "name");
        emp_json_write_text(json, emp_accessibility_name(widget));
    }
    if (lv_obj_check_type(widget, &lv_label_class)) {
        emp_json_write_key(json, "text");
        emp_json_write_text(json, lv_label_get_text(widget));
    }
}

static void write_widget(emp_json_writer_t *json, lv_obj_t *widget)
{
    const float scale = emp_display_scale(lv_obj_get_display(widget));
    const uint32_t number = emp_mcp_number_of(widget);
    lv_obj_t *parent = lv_obj_get_parent(widget);
    const emp_mcp_value_t value = emp_mcp_value_of(widget);
    lv_area_t box;
    lv_obj_get_coords(widget, &box);
    emp_json_write_object(json);
    emp_json_write_key(json, "widget");
    emp_json_write_number(json, number);
    if (parent != NULL) {
        emp_json_write_key(json, "parent");
        emp_json_write_number(json, emp_mcp_number_of(parent));
    }
    emp_json_write_key(json, "type");
    emp_json_write_text(json, emp_inspector_class_name(widget));
    write_texts(json, widget);
    emp_mcp_write_value(json, &value);
    write_length(json, "x", box.x1, scale);
    write_length(json, "y", box.y1, scale);
    write_length(json, "width", lv_area_get_width(&box), scale);
    write_length(json, "height", lv_area_get_height(&box), scale);
    write_states(json, widget, &value);
    write_styles(json, widget);
    if (lv_obj_is_hidden(widget)) {
        emp_json_write_key(json, "hidden");
        emp_json_write_bool(json, true);
    }
    if (emp_mcp_has_preview(number)) {
        emp_json_write_key(json, "preview");
        emp_json_write_bool(json, true);
    }
    emp_json_write_object_end(json);
}

/* Writes the widget and all widgets in it. count is the number of widgets in the result. */
static void write_tree(emp_json_writer_t *json, uint32_t number, uint32_t *count)
{
    lv_obj_t *root = emp_mcp_lay_out(number); /* NULL: the app deleted it. The tree is then empty. */
    for (lv_obj_t *widget = root; widget != NULL && *count <= WIDGETS_MAX; widget = next_widget(root, widget)) {
        if (*count < WIDGETS_MAX) {
            write_widget(json, widget);
        }
        *count += 1U;
    }
}

void emp_mcp_get_widget_tree(emp_mcp_call_t *call)
{
    emp_json_writer_t *json = &call->answer->json;
    lv_obj_t *root = emp_mcp_read_widget(call, "widget");
    if (call->answer->error[0] != '\0') {
        return;
    }
    uint32_t count = 0;
    emp_json_write_object(json);
    emp_json_write_key(json, "widgets");
    emp_json_write_array(json);
    if (root != NULL) {
        write_tree(json, emp_mcp_number_of(root), &count);
    }
    /* Dialogs and open lists are on the top layer. The inspector is on the system layer, and it is not a part of the app. */
    lv_display_t *display = root == NULL ? lv_display_get_next(NULL) : NULL;
    while (display != NULL) {
        write_tree(json, emp_mcp_number_of(lv_display_get_screen_active(display)), &count);
        if (lv_obj_get_child_count(lv_display_get_layer_top(display)) > 0U) {
            write_tree(json, emp_mcp_number_of(lv_display_get_layer_top(display)), &count);
        }
        display = lv_display_get_next(display);
    }
    emp_json_write_array_end(json);
    if (count > WIDGETS_MAX) {
        emp_json_write_key(json, "note");
        emp_json_write_text(json, "The list ends after 500 widgets. Use the argument \"widget\" to list a smaller part.");
    }
    emp_json_write_object_end(json);
}

/* --- Theme --- */

static void write_colors(emp_json_writer_t *json)
{
    for (uint32_t id = EMP_COLOR_ID_BACKGROUND; id <= EMP_COLOR_ID_OVERLAY; id++) {
        const emp_color_t color = {.color = (uint16_t)id};
        lv_color32_t value = {0};
        char name[48];
        char text[16];
        emp_color_name(color, name, sizeof(name));
        (void)emp_color_resolve(color, &value); /* Each token of the theme has a value. */
        (void)snprintf(text, sizeof(text), "#%02X%02X%02X%02X", value.red, value.green, value.blue, value.alpha);
        emp_json_write_key(json, name);
        emp_json_write_text(json, text);
    }
}

/* Writes tokens that follow each other. values is a struct of floats with "size" numbers for each token. */
static void write_tokens(emp_json_writer_t *json, uint32_t first, size_t count, const void *values, size_t size)
{
    for (size_t i = 0; i < count; i++) {
        char name[48] = "";
        (void)emp_token_name(first + (uint32_t)i, name, sizeof(name));
        emp_json_write_key(json, name);
        if (size > 1U) {
            emp_json_write_array(json);
        }
        for (size_t j = 0; j < size; j++) {
            float number = 0.0f;
            (void)memcpy(&number, (const unsigned char *)values + (i * size + j) * sizeof(number), sizeof(number));
            emp_json_write_number(json, number == EMP_ZERO ? 0.0 : (double)number); /* A theme contains EMP_ZERO. */
        }
        if (size > 1U) {
            emp_json_write_array_end(json);
        }
    }
}

void emp_mcp_get_theme(emp_mcp_call_t *call)
{
    const emp_tokens_t *tokens = emp_theme_tokens();
    emp_json_writer_t *json = &call->answer->json;
    if (tokens == NULL) {
        (void)emp_mcp_fail(call, "The app has no theme.");
        return;
    }
    emp_json_write_object(json);
    emp_json_write_key(json, "note");
    emp_json_write_text(json, "Colors are #RRGGBBAA. A text size has its size and its line height. A shadow has its offset x, "
                              "offset y, blur, spread and opacity in percent. A step is the unit of spacing.");
    emp_json_write_key(json, "step");
    emp_json_write_number(json, (double)tokens->spacing);
    write_colors(json);
    write_tokens(json, EMP_RADIUS_ID_XS, sizeof(tokens->radius) / sizeof(float), &tokens->radius, 1);
    write_tokens(json, EMP_TEXT_ID_XS, sizeof(tokens->text) / sizeof(emp_text_metrics_t), &tokens->text,
                 sizeof(emp_text_metrics_t) / sizeof(float));
    write_tokens(json, EMP_SHADOW_ID_2XS, sizeof(tokens->shadow) / sizeof(emp_shadow_values_t),
                 &tokens->shadow, sizeof(emp_shadow_values_t) / sizeof(float));
    emp_json_write_key(json, "EMP_FONT_SANS");
    emp_json_write_text(json, tokens->font.sans);
    emp_json_write_key(json, "EMP_FONT_SERIF");
    emp_json_write_text(json, tokens->font.serif);
    emp_json_write_key(json, "EMP_FONT_MONO");
    emp_json_write_text(json, tokens->font.mono);
    emp_json_write_object_end(json);
}
