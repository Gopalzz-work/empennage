/* The text of the inspector panel. */

#include "inspector_private.h"

#include <emp_internal/style.h>
#include <empennage/display.h>

#include <stdio.h>
#include <string.h>

enum { FACTS_MAX = 96 };

static emp_style_fact_t facts[FACTS_MAX]; /* A steady frame allocates nothing. */

/* Adds a text at the end. A text that is too long is cut. */
static void append(char *text, size_t size, const char *more)
{
    const size_t length = strlen(text);
    (void)snprintf(text + length, size - length, "%s", more);
}

/* --- Header --- */

typedef struct class_name {
    const lv_obj_class_t *class_p;
    const char *name;
} class_name_t;

/* The names of the LVGL classes are private. An app can leave out a widget of LVGL. */
static const class_name_t class_names[] = {
    {&lv_obj_class, "lv_obj"},
#if LV_USE_BUTTON
    {&lv_button_class, "lv_button"},
#endif
#if LV_USE_LABEL
    {&lv_label_class, "lv_label"},
#endif
#if LV_USE_IMAGE
    {&lv_image_class, "lv_image"},
#endif
#if LV_USE_CHECKBOX
    {&lv_checkbox_class, "lv_checkbox"},
#endif
#if LV_USE_SWITCH
    {&lv_switch_class, "lv_switch"},
#endif
#if LV_USE_BAR
    {&lv_bar_class, "lv_bar"},
#endif
#if LV_USE_SLIDER
    {&lv_slider_class, "lv_slider"},
#endif
#if LV_USE_TEXTAREA
    {&lv_textarea_class, "lv_textarea"},
#endif
#if LV_USE_DROPDOWN
    {&lv_dropdown_class, "lv_dropdown"},
#endif
#if LV_USE_TABLE
    {&lv_table_class, "lv_table"},
#endif
};

const char *emp_inspector_class_name(const lv_obj_t *widget)
{
    for (size_t i = 0; i < sizeof(class_names) / sizeof(class_names[0]); i++) {
        if (lv_obj_check_type(widget, class_names[i].class_p)) {
            return class_names[i].name;
        }
    }
    return "Other widget";
}

static void add_states(const lv_obj_t *widget, char *text, size_t size)
{
    static const struct {
        lv_state_t state;
        const char *name;
    } names[] = {
        {LV_STATE_HOVERED, " hover"},     {LV_STATE_FOCUSED, " focused"}, {LV_STATE_FOCUS_KEY, " focus"},
        {LV_STATE_PRESSED, " pressed"},   {LV_STATE_DISABLED, " disabled"}, {LV_STATE_CHECKED, " checked"},
    };
    const unsigned int states = (unsigned int)lv_obj_get_state(widget);
    append(text, size, "\nStates:");
    bool has_state = false;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if ((states & (unsigned int)names[i].state) != 0U) {
            append(text, size, names[i].name);
            has_state = true;
        }
    }
    append(text, size, has_state ? "" : " none");
}

/* Adds the size of each side of one area, in the order of CSS. */
static void add_sides(const char *name, const lv_area_t *outer, const lv_area_t *inner, float scale, char *text,
                      size_t size)
{
    char line[96];
    (void)snprintf(line, sizeof(line), "\n%s: top %.4g, right %.4g, bottom %.4g, left %.4g", name,
                   (double)((float)(inner->y1 - outer->y1) / scale), (double)((float)(outer->x2 - inner->x2) / scale),
                   (double)((float)(outer->y2 - inner->y2) / scale), (double)((float)(inner->x1 - outer->x1) / scale));
    append(text, size, line);
}

static void write_header(const lv_obj_t *widget, char *text, size_t size)
{
    const float scale = emp_display_scale(lv_obj_get_display(widget));
    const emp_box_t box = emp_box_of(widget);
    const lv_area_t *border = &box.areas[EMP_BOX_BORDER];
    const lv_area_t *content = &box.areas[EMP_BOX_CONTENT];
    (void)snprintf(text, size, "%s, %.4g x %.4g px at %.4g, %.4g", emp_inspector_class_name(widget),
                   (double)((float)lv_area_get_width(border) / scale), (double)((float)lv_area_get_height(border) / scale),
                   (double)((float)border->x1 / scale), (double)((float)border->y1 / scale));
    add_states(widget, text, size);
    add_sides("Margin", &box.areas[EMP_BOX_MARGIN], border, scale, text, size);
    add_sides("Border", border, &box.areas[EMP_BOX_PADDING], scale, text, size);
    add_sides("Padding", &box.areas[EMP_BOX_PADDING], content, scale, text, size);
    char line[64];
    (void)snprintf(line, sizeof(line), "\nContent: %.4g x %.4g", (double)((float)lv_area_get_width(content) / scale),
                   (double)((float)lv_area_get_height(content) / scale));
    append(text, size, line);
}

/* --- Values --- */

typedef struct part_name {
    lv_part_t part;
    const char *name;
} part_name_t;

static const part_name_t part_names[] = {
    {LV_PART_MAIN, "main"},         {LV_PART_SCROLLBAR, "scrollbar"}, {LV_PART_INDICATOR, "indicator"},
    {LV_PART_KNOB, "knob"},         {LV_PART_SELECTED, "selected"},   {LV_PART_ITEMS, "items"},
    {LV_PART_CURSOR, "cursor"},
};

static void add_styles(const char *const *names, size_t count, const char *part, char *text, size_t size)
{
    append(text, size, "\nStyles of ");
    append(text, size, part);
    append(text, size, count > 0U ? ": " : ": none");
    for (size_t i = 0; i < count; i++) {
        append(text, size, i > 0U ? ", " : "");
        append(text, size, names[i]);
    }
}

static void add_source(const emp_style_fact_t *fact, char *text, size_t size)
{
    static const char *const block_names[] = {"base", "sm", "md", "lg", "hover", "focus", "pressed", "disabled"};
    char line[96];
    if (fact->source == EMP_SOURCE_STYLE) {
        (void)snprintf(line, sizeof(line), "%.48s, %s", fact->style, block_names[fact->block]);
    } else {
        (void)snprintf(line, sizeof(line), "%s", fact->source == EMP_SOURCE_LOCAL ? "local LVGL style" : "LVGL");
    }
    append(text, size, line);
    append(text, size, fact->inherited ? ", inherited" : "");
    append(text, size, fact->changing ? ", changing" : "");
}

static void add_line(emp_inspector_text_t *text, const char *name, const char *value, const emp_style_fact_t *fact)
{
    const char *line_end = text->names[0] != '\0' ? "\n" : "";
    append(text->names, sizeof(text->names), line_end);
    append(text->names, sizeof(text->names), name);
    append(text->values, sizeof(text->values), line_end);
    append(text->values, sizeof(text->values), value);
    append(text->sources, sizeof(text->sources), line_end);
    if (fact != NULL) {
        add_source(fact, text->sources, sizeof(text->sources));
    }
}

static void add_part(const lv_obj_t *widget, const part_name_t *part, emp_inspector_text_t *text)
{
    const char *names[EMP_STYLES_MAX];
    size_t style_count = 0;
    size_t fact_count = 0;
    if (emp_style_names(widget, part->part, names, &style_count) != EMP_OK ||
        emp_style_describe(widget, part->part, facts, FACTS_MAX, &fact_count) == EMP_ERROR_INVALID_ARGUMENT) {
        return;
    }
    /* The LVGL theme gives a scrollbar to each widget. */
    const bool is_shown = part->part == LV_PART_MAIN || style_count > 0U ||
                          (fact_count > 0U && part->part != LV_PART_SCROLLBAR);
    if (!is_shown) {
        return;
    }
    add_styles(names, style_count, part->name, text->header, sizeof(text->header));
    if (part->part != LV_PART_MAIN) {
        add_line(text, "", "", NULL);
        add_line(text, part->name, "", NULL);
    }
    for (size_t i = 0; i < fact_count && i < FACTS_MAX; i++) {
        add_line(text, facts[i].field, facts[i].value, &facts[i]);
    }
}

void emp_inspector_describe(lv_obj_t *widget, emp_inspector_text_t *text)
{
    text->header[0] = text->names[0] = text->values[0] = text->sources[0] = '\0';
    if (widget == NULL) {
        append(text->header, sizeof(text->header), "Click a widget to select it.\nClick it again to select its parent.");
        return;
    }
    write_header(widget, text->header, sizeof(text->header));
    for (size_t i = 0; i < sizeof(part_names) / sizeof(part_names[0]); i++) {
        add_part(widget, &part_names[i], text);
    }
}
