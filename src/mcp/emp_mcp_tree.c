/* The tools that list the widgets and the theme. */

#include "mcp_private.h"

#include <emp_internal/inspector.h>
#include <emp_internal/memory.h>
#include <emp_internal/style.h>
#include <empennage/component.h>
#include <empennage/display.h>
#include <empennage/theme.h>

#include <stdio.h>
#include <string.h>

enum {
    WIDGETS_MAX = 500, /* in one result */
    STATES_MAX = 7
};

static const char limit_note[] =
    "The list ends after 500 widgets. Use the argument \"widget\" to list a smaller part.";

/* --- The facts of a widget --- */

static void write_length(emp_json_writer_t *json, const char *key, int32_t display_pixels, float scale)
{
    emp_json_write_key(json, key);
    emp_json_write_number(json, (double)((float)display_pixels / scale));
}

/* Returns the count of the states. */
static size_t find_states(const lv_obj_t *widget, const emp_mcp_value_t *value, const char *found[STATES_MAX])
{
    static const struct {
        lv_state_t state;
        const char *name;
    } names[] = {
        {LV_STATE_HOVERED, "hover"},     {LV_STATE_FOCUS_KEY, "focus"}, {LV_STATE_PRESSED, "pressed"},
        {LV_STATE_DISABLED, "disabled"}, {LV_STATE_CHECKED, "checked"},
    };
    const unsigned int states = (unsigned int)lv_obj_get_state(widget);
    size_t count = 0;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if ((states & (unsigned int)names[i].state) != 0U) {
            found[count++] = names[i].name;
        }
    }
    if (value->is_read_only) {
        found[count++] = "read_only";
    }
    if (value->has_error) {
        found[count++] = "error";
    }
    return count;
}

/* --- The full tree: one object for each widget --- */

static void write_states(emp_json_writer_t *json, const lv_obj_t *widget, const emp_mcp_value_t *value)
{
    const char *states[STATES_MAX];
    const size_t count = find_states(widget, value, states);
    emp_json_write_key(json, "states");
    emp_json_write_array(json);
    for (size_t i = 0; i < count; i++) {
        emp_json_write_text(json, states[i]);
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
    const emp_role_t role = emp_accessibility_role(widget);
    if (role != EMP_ROLE_NONE) {
        emp_json_write_key(json, "component");
        emp_json_write_text(json, emp_mcp_role_name(role));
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

static void write_full_tree(emp_json_writer_t *json, const emp_mcp_search_t *search, lv_obj_t *root)
{
    uint32_t count = 0;
    emp_json_write_object(json);
    emp_json_write_key(json, "widgets");
    emp_json_write_array(json);
    lv_obj_t *widget = emp_mcp_find_widget(search, root, NULL);
    for (; widget != NULL && count < WIDGETS_MAX; count++) {
        write_widget(json, widget);
        widget = emp_mcp_find_widget(search, root, widget);
    }
    emp_json_write_array_end(json);
    if (widget != NULL) {
        emp_json_write_key(json, "note");
        emp_json_write_text(json, limit_note);
    }
    emp_json_write_object_end(json);
}

/* --- The short tree: one line for each component and each text --- */

/* The lines are not JSON, but the writer has the memory, the limit and the quotation marks for them. */
static void write_plain(emp_json_writer_t *lines, const char *text)
{
    lines->needs_comma = false;
    emp_json_write_value(lines, text, strlen(text));
    lines->needs_comma = false;
}

static bool is_in_hidden(const lv_obj_t *widget)
{
    while (widget != NULL && !lv_obj_is_hidden(widget)) {
        widget = lv_obj_get_parent(widget);
    }
    return widget != NULL;
}

/* Writes the value as in the full tree. For a label with a different name, the text is the value. */
static void write_line_value(emp_json_writer_t *lines, const lv_obj_t *widget, const emp_mcp_value_t *value)
{
    const bool has_text = lv_obj_check_type(widget, &lv_label_class) &&
                          strcmp(lv_label_get_text(widget), emp_mcp_name_of(widget)) != 0;
    if (value->kind == EMP_MCP_VALUE_NONE && !has_text) {
        return;
    }
    write_plain(lines, " ");
    emp_json_write_object(lines);
    emp_mcp_write_value(lines, value);
    if (has_text) {
        emp_json_write_key(lines, "text");
        emp_json_write_text(lines, lv_label_get_text(widget));
    }
    emp_json_write_object_end(lines);
}

static void write_line(emp_json_writer_t *lines, lv_obj_t *widget)
{
    const emp_mcp_value_t value = emp_mcp_value_of(widget);
    const char *states[STATES_MAX];
    const size_t count = find_states(widget, &value, states);
    if (lines->length > 0U) {
        write_plain(lines, "\n");
    }
    emp_json_write_number(lines, emp_mcp_number_of(widget));
    write_plain(lines, " ");
    write_plain(lines, emp_mcp_role_name(emp_mcp_role_of(widget)));
    write_plain(lines, " ");
    emp_json_write_text(lines, emp_mcp_name_of(widget));
    write_line_value(lines, widget, &value);
    for (size_t i = 0; i < count; i++) {
        write_plain(lines, " ");
        write_plain(lines, states[i]);
    }
    if (is_in_hidden(widget)) {
        write_plain(lines, " hidden");
    }
}

/* The result is one JSON string with all lines. The program empennage_mcp gives the agent its text. */
static void write_short_tree(emp_json_writer_t *json, const emp_mcp_search_t *search, lv_obj_t *root)
{
    emp_json_writer_t lines = emp_json_writer_open(json->limit);
    lv_obj_t *widget = emp_mcp_find_widget(search, root, NULL);
    for (uint32_t count = 0; widget != NULL && count < WIDGETS_MAX; count++) {
        write_line(&lines, widget);
        widget = emp_mcp_find_widget(search, root, widget);
    }
    if (widget != NULL) {
        write_plain(&lines, "\n");
        write_plain(&lines, limit_note);
    } else if (lines.length == 0U) {
        write_plain(&lines, "No widget fits.");
    }
    if (emp_json_writer_result(&lines) == EMP_OK) {
        emp_json_write_text(json, lines.text);
    } else {
        json->result = emp_json_writer_result(&lines); /* The call then has the error. */
    }
    emp_free(lines.text);
}

/* --- The tool --- */

/* A callback of the app for the new layout can delete a widget. Thus the layout comes before the list. */
static void lay_out_windows(void)
{
    lv_display_t *display = lv_display_get_next(NULL);
    while (display != NULL) {
        (void)emp_mcp_lay_out(emp_mcp_number_of(lv_display_get_screen_active(display)));
        (void)emp_mcp_lay_out(emp_mcp_number_of(lv_display_get_layer_top(display)));
        display = lv_display_get_next(display);
    }
}

void emp_mcp_get_widget_tree(emp_mcp_call_t *call)
{
    emp_mcp_search_t search;
    lv_obj_t *root = emp_mcp_read_widget(call, "widget");
    if (!emp_mcp_read_search(call, &search) || call->answer->error[0] != '\0') {
        return;
    }
    search.has_all = emp_mcp_read_bool(call, "all");
    if (root == NULL) {
        lay_out_windows();
    } else {
        root = emp_mcp_lay_out(emp_mcp_number_of(root));
        if (root == NULL) {
            (void)emp_mcp_fail(call, "The app deleted the widget when its layout changed.");
            return;
        }
    }
    if (search.has_all) {
        write_full_tree(&call->answer->json, &search, root);
    } else {
        write_short_tree(&call->answer->json, &search, root);
    }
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
