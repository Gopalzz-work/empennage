/* The final values of a widget and their sources, for the inspector.
 *
 * LVGL does not tell which style supplied a value, and its list of styles is private. This file finds a style of
 * Empennage with a mark: it writes a unique value into the LVGL style, reads the widget and restores the old value. If
 * the widget returns the mark, the style supplies the value. LVGL sends no event and calculates nothing for this,
 * because nobody reports a change. A style of the app is never marked. For the other sources, the file compares the
 * values.
 *
 * During a transition, one more LVGL style has the values of this moment. To find the source of the end value, the file
 * takes the property out of this style for a moment. */

#include "style_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <empennage/display.h>

#include <stdio.h>
#include <string.h>

/* --- The table of the facts --- */

enum { CANDIDATES_MAX = 3 };

/* A field that can supply a fact */
typedef struct candidate {
    size_t offset;
    emp_value_kind_t kind;
    bool is_used; /* false: the end of the list */
} candidate_t;

/* When a fact exists */
typedef enum condition {
    ALWAYS,
    MAIN_PART,
    OTHER_PART,
    NOT_GRID,
    IN_GRID,
    GRID_CHILD,       /* The parent is a grid. */
    WITH_WRAP,        /* a flex with more than one line */
    PLAIN,            /* The background has one color. */
    GRADIENT,         /* The background has a gradient from the left or from the top, or it is not from Empennage. */
    REVERSED_GRADIENT /* LVGL has the colors in the opposite order. */
} condition_t;

typedef enum rule_type {
    PLAIN_VALUE,
    OPACITY,  /* a fact only if the source is different from the source of the color, which is the rule before */
    TRACKS,   /* emp_grid_place.c writes local LVGL styles for the tracks of a style. */
    CELL,     /* emp_grid_place.c also writes local LVGL styles for the cell. */
    TEXT,     /* Empennage joins these fields with those of the parents. A value of LVGL has no such field. */
    FONT,     /* as TEXT, but a font of LVGL is a fact */
    NO_VALUE  /* The field has no property in LVGL. */
} rule_type_t;

typedef struct rule {
    const char *name;
    lv_style_prop_t property;
    emp_value_kind_t kind;
    rule_type_t type;
    condition_t condition;
    lv_style_prop_t opacity; /* for a color. LV_STYLE_PROP_INV: none */
    candidate_t candidates[CANDIDATES_MAX]; /* The first one that is set supplied the value. */
} rule_t;

#define FROM(field, value_kind) {offsetof(emp_style_values_t, field), (value_kind), true}
#define STEPS(field) FROM(field, EMP_VALUE_STEPS)
#define ONE_FIELD(field, property, kind, condition) \
    {#field, property, kind, PLAIN_VALUE, condition, LV_STYLE_PROP_INV, {FROM(field, kind)}}
#define ONE_COLOR(field, property, opacity, condition) \
    {#field, property, EMP_VALUE_COLOR, PLAIN_VALUE, condition, opacity, {FROM(field, EMP_VALUE_COLOR)}}
#define SIDE(side, both, all, property) \
    {#side, property, EMP_VALUE_STEPS, PLAIN_VALUE, ALWAYS, LV_STYLE_PROP_INV, {STEPS(side), STEPS(both), STEPS(all)}}
#define COLOR_OPACITY(name, property, condition, field) \
    {name, property, EMP_VALUE_OPACITY, OPACITY, condition, LV_STYLE_PROP_INV, {FROM(field, EMP_VALUE_OPACITY)}}
#define MOTION(field, kind) \
    {#field, LV_STYLE_PROP_INV, kind, NO_VALUE, ALWAYS, LV_STYLE_PROP_INV, {FROM(field, kind)}}

/* In the order of style_fields.inc */
static const rule_t rules[] = {
    ONE_FIELD(flow, LV_STYLE_LAYOUT, EMP_VALUE_FLOW, ALWAYS),
    ONE_FIELD(justify, LV_STYLE_FLEX_MAIN_PLACE, EMP_VALUE_FLEX_ALIGN, NOT_GRID),
    ONE_FIELD(justify, LV_STYLE_GRID_COLUMN_ALIGN, EMP_VALUE_GRID_ALIGN, IN_GRID),
    ONE_FIELD(items, LV_STYLE_FLEX_CROSS_PLACE, EMP_VALUE_FLEX_ALIGN, NOT_GRID),
    ONE_FIELD(content, LV_STYLE_FLEX_TRACK_PLACE, EMP_VALUE_FLEX_ALIGN, WITH_WRAP),
    ONE_FIELD(content, LV_STYLE_GRID_ROW_ALIGN, EMP_VALUE_GRID_ALIGN, IN_GRID),
    {"gap_x", LV_STYLE_PAD_COLUMN, EMP_VALUE_STEPS, PLAIN_VALUE, ALWAYS, LV_STYLE_PROP_INV, {STEPS(gap_x), STEPS(gap)}},
    {"gap_y", LV_STYLE_PAD_ROW, EMP_VALUE_STEPS, PLAIN_VALUE, ALWAYS, LV_STYLE_PROP_INV, {STEPS(gap_y), STEPS(gap)}},
    {"cols", LV_STYLE_GRID_COLUMN_DSC_ARRAY, EMP_VALUE_TRACKS, TRACKS, IN_GRID, LV_STYLE_PROP_INV,
     {FROM(col_tracks, EMP_VALUE_TRACKS), FROM(cols, EMP_VALUE_COUNT)}},
    {"rows", LV_STYLE_GRID_ROW_DSC_ARRAY, EMP_VALUE_TRACKS, TRACKS, IN_GRID, LV_STYLE_PROP_INV,
     {FROM(row_tracks, EMP_VALUE_TRACKS), FROM(rows, EMP_VALUE_COUNT)}},

    ONE_FIELD(grow, LV_STYLE_FLEX_GROW, EMP_VALUE_COUNT, ALWAYS),
    {"col_start", LV_STYLE_GRID_CELL_COLUMN_POS, EMP_VALUE_COUNT, CELL, GRID_CHILD, LV_STYLE_PROP_INV,
     {FROM(col_start, EMP_VALUE_COUNT)}},
    {"row_start", LV_STYLE_GRID_CELL_ROW_POS, EMP_VALUE_COUNT, CELL, GRID_CHILD, LV_STYLE_PROP_INV,
     {FROM(row_start, EMP_VALUE_COUNT)}},
    ONE_FIELD(col_span, LV_STYLE_GRID_CELL_COLUMN_SPAN, EMP_VALUE_COUNT, ALWAYS),
    ONE_FIELD(row_span, LV_STYLE_GRID_CELL_ROW_SPAN, EMP_VALUE_COUNT, ALWAYS),
    ONE_FIELD(justify_self, LV_STYLE_GRID_CELL_X_ALIGN, EMP_VALUE_GRID_ALIGN, ALWAYS),
    ONE_FIELD(self, LV_STYLE_GRID_CELL_Y_ALIGN, EMP_VALUE_GRID_ALIGN, ALWAYS),
    ONE_FIELD(left, LV_STYLE_X, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(top, LV_STYLE_Y, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(translate_x, LV_STYLE_TRANSLATE_X, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(translate_y, LV_STYLE_TRANSLATE_Y, EMP_VALUE_LENGTH, ALWAYS),

    ONE_FIELD(w, LV_STYLE_WIDTH, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(h, LV_STYLE_HEIGHT, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(min_w, LV_STYLE_MIN_WIDTH, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(min_h, LV_STYLE_MIN_HEIGHT, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(max_w, LV_STYLE_MAX_WIDTH, EMP_VALUE_LENGTH, ALWAYS),
    ONE_FIELD(max_h, LV_STYLE_MAX_HEIGHT, EMP_VALUE_LENGTH, ALWAYS),

    SIDE(pad_t, pad_y, pad, LV_STYLE_PAD_TOP),
    SIDE(pad_r, pad_x, pad, LV_STYLE_PAD_RIGHT),
    SIDE(pad_b, pad_y, pad, LV_STYLE_PAD_BOTTOM),
    SIDE(pad_l, pad_x, pad, LV_STYLE_PAD_LEFT),
    SIDE(margin_t, margin_y, margin, LV_STYLE_MARGIN_TOP),
    SIDE(margin_r, margin_x, margin, LV_STYLE_MARGIN_RIGHT),
    SIDE(margin_b, margin_y, margin, LV_STYLE_MARGIN_BOTTOM),
    SIDE(margin_l, margin_x, margin, LV_STYLE_MARGIN_LEFT),

    ONE_COLOR(bg, LV_STYLE_BG_COLOR, LV_STYLE_BG_OPA, PLAIN),
    COLOR_OPACITY("bg_opa", LV_STYLE_BG_OPA, PLAIN, bg),
    ONE_FIELD(gradient, LV_STYLE_BG_GRAD_DIR, EMP_VALUE_GRADIENT, ALWAYS),
    ONE_COLOR(from, LV_STYLE_BG_COLOR, LV_STYLE_BG_MAIN_OPA, GRADIENT),
    ONE_COLOR(to, LV_STYLE_BG_GRAD_COLOR, LV_STYLE_BG_GRAD_OPA, GRADIENT),
    ONE_COLOR(from, LV_STYLE_BG_GRAD_COLOR, LV_STYLE_BG_GRAD_OPA, REVERSED_GRADIENT),
    ONE_COLOR(to, LV_STYLE_BG_COLOR, LV_STYLE_BG_MAIN_OPA, REVERSED_GRADIENT),
    ONE_FIELD(radius, LV_STYLE_RADIUS, EMP_VALUE_RADIUS, ALWAYS),
    ONE_FIELD(clip, LV_STYLE_CLIP_CORNER, EMP_VALUE_CLIP, ALWAYS),
    ONE_FIELD(border, LV_STYLE_BORDER_WIDTH, EMP_VALUE_PIXELS, ALWAYS),
    ONE_FIELD(border_sides, LV_STYLE_BORDER_SIDE, EMP_VALUE_SIDES, ALWAYS),
    ONE_COLOR(border_color, LV_STYLE_BORDER_COLOR, LV_STYLE_BORDER_OPA, ALWAYS),
    COLOR_OPACITY("border_opa", LV_STYLE_BORDER_OPA, ALWAYS, border_color),
    ONE_FIELD(outline, LV_STYLE_OUTLINE_WIDTH, EMP_VALUE_PIXELS, ALWAYS),
    ONE_FIELD(outline_offset, LV_STYLE_OUTLINE_PAD, EMP_VALUE_PIXELS, ALWAYS),
    ONE_COLOR(outline_color, LV_STYLE_OUTLINE_COLOR, LV_STYLE_OUTLINE_OPA, ALWAYS),
    COLOR_OPACITY("outline_opa", LV_STYLE_OUTLINE_OPA, ALWAYS, outline_color),
    {"shadow", LV_STYLE_SHADOW_WIDTH, EMP_VALUE_BLUR_WIDTH, PLAIN_VALUE, ALWAYS, LV_STYLE_PROP_INV,
     {FROM(shadow, EMP_VALUE_SHADOW)}},
    {"shadow_color", LV_STYLE_SHADOW_COLOR, EMP_VALUE_COLOR, PLAIN_VALUE, ALWAYS, LV_STYLE_SHADOW_OPA,
     {FROM(shadow_color, EMP_VALUE_COLOR), FROM(shadow, EMP_VALUE_SHADOW)}},
    {"shadow_opa", LV_STYLE_SHADOW_OPA, EMP_VALUE_OPACITY, OPACITY, ALWAYS, LV_STYLE_PROP_INV,
     {FROM(shadow_color, EMP_VALUE_OPACITY), FROM(shadow, EMP_VALUE_OPACITY)}},
    ONE_FIELD(opacity, LV_STYLE_OPA_LAYERED, EMP_VALUE_OPACITY, MAIN_PART),
    {"opa", LV_STYLE_OPA, EMP_VALUE_OPACITY, PLAIN_VALUE, MAIN_PART, LV_STYLE_PROP_INV, {{0}}}, /* only from LVGL */
    ONE_FIELD(opacity, LV_STYLE_OPA, EMP_VALUE_OPACITY, OTHER_PART),
    {"backdrop_blur", LV_STYLE_BLUR_RADIUS, EMP_VALUE_PIXELS, PLAIN_VALUE, ALWAYS, LV_STYLE_PROP_INV,
     {FROM(backdrop_blur, EMP_VALUE_BLUR)}},

    {"font", LV_STYLE_TEXT_FONT, EMP_VALUE_FONT_HEIGHT, FONT, ALWAYS, LV_STYLE_PROP_INV, {FROM(font, EMP_VALUE_FONT)}},
    {"text_size", LV_STYLE_TEXT_FONT, EMP_VALUE_TEXT_SIZE, TEXT, ALWAYS, LV_STYLE_PROP_INV,
     {FROM(text_size, EMP_VALUE_TEXT_SIZE)}},
    {"weight", LV_STYLE_TEXT_FONT, EMP_VALUE_WEIGHT, TEXT, ALWAYS, LV_STYLE_PROP_INV, {FROM(weight, EMP_VALUE_WEIGHT)}},
    ONE_COLOR(text_color, LV_STYLE_TEXT_COLOR, LV_STYLE_TEXT_OPA, ALWAYS),
    COLOR_OPACITY("text_opa", LV_STYLE_TEXT_OPA, ALWAYS, text_color),
    ONE_FIELD(text_align, LV_STYLE_TEXT_ALIGN, EMP_VALUE_TEXT_ALIGN, ALWAYS),
    {"leading", LV_STYLE_TEXT_LINE_SPACE, EMP_VALUE_PIXELS, TEXT, ALWAYS, LV_STYLE_PROP_INV,
     {FROM(leading, EMP_VALUE_LEADING), FROM(text_size, EMP_VALUE_TEXT_SIZE_NAME)}},
    {"tracking", LV_STYLE_TEXT_LETTER_SPACE, EMP_VALUE_PIXELS, TEXT, ALWAYS, LV_STYLE_PROP_INV,
     {FROM(tracking, EMP_VALUE_TRACKING)}},
    ONE_FIELD(decoration, LV_STYLE_TEXT_DECOR, EMP_VALUE_DECORATION, ALWAYS),

    MOTION(transition, EMP_VALUE_TRANSITION),
    MOTION(duration, EMP_VALUE_MILLISECONDS),
    MOTION(delay, EMP_VALUE_MILLISECONDS),
    MOTION(ease, EMP_VALUE_EASE),
};

enum { RULE_COUNT = sizeof(rules) / sizeof(rules[0]) };

/* --- Who supplies an LVGL property --- */

typedef struct supplier {
    emp_style_source_t source;
    lv_obj_t *widget; /* the widget that has the source, or a child of it if LVGL does not tell */
    const emp_sheet_t *sheet; /* EMP_SOURCE_STYLE: the sheet and its block */
    emp_sheet_block_t *block;
    bool inherited;
    bool changing; /* A transition supplies the value of this moment. */
} supplier_t;

/* The values are copies of one LVGL style, thus all bytes are equal. */
static bool is_same_value(lv_style_value_t first, lv_style_value_t second)
{
    return memcmp(&first, &second, sizeof(first)) == 0;
}

/* Returns the block that LVGL uses for these states: the one with the highest number that has the property.
 * LV_STYLE_PROP_INV selects a block for each property. */
static emp_sheet_block_t *find_block(const emp_sheet_t *sheet, lv_state_t states, lv_style_prop_t property)
{
    emp_sheet_block_t *found = NULL;
    for (size_t i = 0; i < sheet->block_count; i++) {
        emp_sheet_block_t *block = &sheet->blocks[i];
        lv_style_value_t value;
        const bool applies = ((unsigned int)block->states & ~(unsigned int)states) == 0U;
        const bool has_property = property == LV_STYLE_PROP_INV ||
                                  lv_style_get_prop(&block->style, property, &value) == LV_STYLE_RES_FOUND;
        if (applies && has_property && (found == NULL || block->states > found->states)) {
            found = block;
        }
    }
    return found;
}

/* Returns true if this LVGL style supplies the property that the reader has. The style has the property. */
static bool is_supplied_by(const lv_obj_t *reader, lv_part_t part, lv_style_prop_t property, lv_style_t *style)
{
    static const char mark = 0; /* No other value is equal to the address of this object. */
    lv_style_value_t old_value;
    if (lv_style_get_prop(style, property, &old_value) != LV_STYLE_RES_FOUND) {
        return false;
    }
    lv_style_set_prop(style, property, (lv_style_value_t){.ptr = &mark});
    const lv_style_value_t value = lv_obj_get_style_prop(reader, part, property);
    lv_style_set_prop(style, property, old_value);
    return value.ptr == &mark;
}

/* Finds the strongest local LVGL style with the property. LVGL uses the one with the highest number of states. */
static bool find_local(lv_obj_t *widget, lv_part_t part, lv_style_prop_t property, lv_style_value_t *value)
{
    const unsigned int states = (unsigned int)lv_obj_get_state(widget);
    unsigned int subset = states;
    /* Goes through all combinations of the active states, from the highest number to 0. */
    while (true) {
        const lv_style_selector_t selector = (lv_style_selector_t)part | (lv_style_selector_t)subset;
        if (lv_obj_get_local_style_prop(widget, property, value, selector) == LV_STYLE_RES_FOUND) {
            return true;
        }
        if (subset == 0U) {
            return false;
        }
        subset = (subset - 1U) & states;
    }
}

/* Finds the source on one part of a widget. final is the value that the reader has. */
static bool find_on_part(const lv_obj_t *reader, lv_part_t reader_part, lv_style_prop_t property,
                         lv_style_value_t final, lv_obj_t *widget, lv_part_t part, supplier_t *supplier)
{
    const emp_sheet_t *sheet = emp_style_sheet_of(widget, part);
    emp_sheet_block_t *block = sheet != NULL ? find_block(sheet, lv_obj_get_state(widget), property) : NULL;
    if (block != NULL && is_supplied_by(reader, reader_part, property, &block->style)) {
        *supplier = (supplier_t){.source = EMP_SOURCE_STYLE, .widget = widget, .sheet = sheet, .block = block};
        return true;
    }
    lv_style_value_t local;
    if (find_local(widget, part, property, &local) && is_same_value(local, final)) {
        *supplier = (supplier_t){.source = EMP_SOURCE_LOCAL, .widget = widget};
        return true;
    }
    return false;
}

/* Finds the source without a transition. Returns false if nothing supplies the property. */
static bool find_end_supplier(lv_obj_t *widget, lv_part_t part, lv_style_prop_t property, supplier_t *supplier)
{
    const lv_style_selector_t selector = (lv_style_selector_t)part | (lv_style_selector_t)lv_obj_get_state(widget);
    if (!lv_obj_has_style_prop(widget, selector, property)) {
        return false;
    }
    const lv_style_value_t final = lv_obj_get_style_prop(widget, part, property);
    if (find_on_part(widget, part, property, final, widget, part, supplier)) {
        return true;
    }
    *supplier = (supplier_t){.source = EMP_SOURCE_LVGL, .widget = widget};
    if (!lv_style_prop_has_flag(property, LV_STYLE_PROP_FLAG_INHERITABLE)) {
        return true;
    }
    /* LVGL searches the main part of the widget first, then the main part of each parent. */
    lv_obj_t *source = part == LV_PART_MAIN ? lv_obj_get_parent(widget) : widget;
    if (source != NULL) {
        supplier->inherited = is_same_value(final, lv_obj_get_style_prop(source, LV_PART_MAIN, property));
    }
    while (source != NULL && supplier->inherited) {
        if (find_on_part(widget, part, property, final, source, LV_PART_MAIN, supplier)) {
            supplier->inherited = true;
            return true;
        }
        source = lv_obj_get_parent(source);
    }
    return true;
}

/* Returns the style of the transition that supplies the property now, or NULL. It can be a transition of a parent. */
static lv_style_t *find_transition(lv_obj_t *widget, lv_part_t part, lv_style_prop_t property)
{
    const bool is_inheritable = lv_style_prop_has_flag(property, LV_STYLE_PROP_FLAG_INHERITABLE);
    lv_obj_t *source = widget;
    lv_part_t source_part = part;
    while (source != NULL) {
        lv_style_t *overlay = emp_transition_overlay(source, source_part);
        if (overlay != NULL && is_supplied_by(widget, part, property, overlay)) {
            return overlay;
        }
        if (!is_inheritable) {
            return NULL;
        }
        source = source_part == LV_PART_MAIN ? lv_obj_get_parent(source) : source;
        source_part = LV_PART_MAIN;
    }
    return NULL;
}

/* Returns false if nothing supplies the property. */
static bool find_supplier(lv_obj_t *widget, lv_part_t part, lv_style_prop_t property, supplier_t *supplier)
{
    lv_style_t *overlay = find_transition(widget, part, property);
    lv_style_value_t now;
    if (overlay == NULL || lv_style_get_prop(overlay, property, &now) != LV_STYLE_RES_FOUND) {
        return find_end_supplier(widget, part, property, supplier);
    }
    (void)lv_style_remove_prop(overlay, property);
    if (!find_end_supplier(widget, part, property, supplier)) {
        *supplier = (supplier_t){.source = EMP_SOURCE_LVGL, .widget = widget}; /* The end is the default of LVGL. */
    }
    lv_style_set_prop(overlay, property, now);
    supplier->changing = true;
    return true;
}

/* --- Which field, style and block of Empennage --- */

typedef struct origin {
    const candidate_t *candidate;
    const emp_shared_style_t *style;
    emp_style_block_t block;
} origin_t;

/* Finds the field that supplied the final value of a sheet. The last style and block that set it supplied it. Returns
 * false if no field of the rule is set. */
static bool find_origin(const emp_sheet_t *sheet, lv_state_t states, const rule_t *rule, origin_t *origin)
{
    emp_style_values_t values;
    emp_style_join(&sheet->key, states, &values);
    origin->candidate = NULL;
    for (size_t i = 0; i < CANDIDATES_MAX && rule->candidates[i].is_used && origin->candidate == NULL; i++) {
        if (emp_style_has_field(&values, rule->candidates[i].offset)) {
            origin->candidate = &rule->candidates[i];
        }
    }
    if (origin->candidate == NULL) {
        return false;
    }
    for (int block = EMP_BLOCK_BASE; block < EMP_STYLE_BLOCK_COUNT; block++) {
        for (size_t i = 0; i < sheet->key.style_count; i++) {
            const emp_shared_style_t *style = sheet->key.styles[i];
            if (emp_style_block_applies(&sheet->key, states, (emp_style_block_t)block) &&
                emp_style_has_field(emp_style_get_block(&style->style, (emp_style_block_t)block),
                                    origin->candidate->offset)) {
                origin->style = style;
                origin->block = (emp_style_block_t)block;
            }
        }
    }
    return true;
}

/* A widget inherits each text field separately, and only from the values without a state. See find_inherited_text. */
static bool find_text_origin(supplier_t *supplier, const rule_t *rule, lv_part_t part, origin_t *origin)
{
    if (find_origin(supplier->sheet, supplier->block->states, rule, origin)) {
        return true;
    }
    const bool is_other_part = part != LV_PART_MAIN && !supplier->inherited;
    lv_obj_t *source = is_other_part ? supplier->widget : lv_obj_get_parent(supplier->widget);
    supplier->inherited = true;
    while (source != NULL) {
        const emp_sheet_t *sheet = emp_style_sheet_of(source, LV_PART_MAIN);
        if (sheet != NULL && find_origin(sheet, LV_STATE_DEFAULT, rule, origin)) {
            return true;
        }
        source = lv_obj_get_parent(source);
    }
    return false;
}

/* --- The facts --- */

/* The widget of one call */
typedef struct context {
    lv_obj_t *widget;
    lv_part_t part;
    float scale;
    bool is_grid;
    bool is_grid_child;
    bool wraps;
    condition_t background; /* PLAIN, GRADIENT or REVERSED_GRADIENT */
} context_t;

static condition_t find_background(lv_obj_t *widget, lv_part_t part)
{
    if (lv_obj_get_style_bg_grad_dir(widget, part) == LV_GRAD_DIR_NONE) {
        return PLAIN;
    }
    supplier_t supplier;
    if (!find_supplier(widget, part, LV_STYLE_BG_GRAD_DIR, &supplier) || supplier.source != EMP_SOURCE_STYLE) {
        return GRADIENT;
    }
    emp_style_values_t values;
    emp_style_join(&supplier.sheet->key, supplier.block->states, &values);
    const bool is_reversed = values.gradient == EMP_GRADIENT_TO_LEFT || values.gradient == EMP_GRADIENT_TO_TOP;
    return is_reversed ? REVERSED_GRADIENT : GRADIENT;
}

static context_t make_context(lv_obj_t *widget, lv_part_t part)
{
    const lv_obj_t *parent = lv_obj_get_parent(widget);
    const bool is_grid = lv_obj_get_style_layout(widget, part) == LV_LAYOUT_GRID;
    return (context_t){
        .widget = widget,
        .part = part,
        .scale = emp_display_scale(lv_obj_get_display(widget)),
        .is_grid = is_grid,
        .is_grid_child = part == LV_PART_MAIN && parent != NULL &&
                         lv_obj_get_style_layout(parent, LV_PART_MAIN) == LV_LAYOUT_GRID,
        .wraps = !is_grid && ((unsigned int)lv_obj_get_style_flex_flow(widget, part) & LV_FLEX_WRAP) != 0U,
        .background = find_background(widget, part),
    };
}

static bool is_true(const context_t *context, condition_t condition)
{
    switch (condition) {
    case MAIN_PART:
        return context->part == LV_PART_MAIN;
    case OTHER_PART:
        return context->part != LV_PART_MAIN;
    case NOT_GRID:
        return !context->is_grid;
    case IN_GRID:
        return context->is_grid;
    case GRID_CHILD:
        return context->is_grid_child;
    case WITH_WRAP:
        return context->wraps;
    case PLAIN:
    case GRADIENT:
    case REVERSED_GRADIENT:
        return context->background == condition;
    default:
        return true;
    }
}

/* Selects the sheet of the part itself. Returns false if the part has no styles. */
static bool use_own_sheet(const context_t *context, supplier_t *supplier)
{
    const emp_sheet_t *sheet = emp_style_sheet_of(context->widget, context->part);
    if (sheet == NULL) {
        return false;
    }
    *supplier = (supplier_t){.source = EMP_SOURCE_STYLE, .widget = context->widget, .sheet = sheet,
                             .block = find_block(sheet, lv_obj_get_state(context->widget), LV_STYLE_PROP_INV)};
    return supplier->block != NULL;
}

/* Returns true if the list starts with the tracks of the style. The placement copies them and adds rows. */
static bool has_tracks(const int32_t *list, const int32_t *style_tracks)
{
    size_t i = 0;
    while (style_tracks[i] != LV_GRID_TEMPLATE_LAST && list[i] == style_tracks[i]) {
        i++;
    }
    return i > 0U && style_tracks[i] == LV_GRID_TEMPLATE_LAST;
}

static bool find_tracks_supplier(const context_t *context, const rule_t *rule, supplier_t *supplier)
{
    if (!find_supplier(context->widget, context->part, rule->property, supplier)) {
        return false;
    }
    supplier_t own;
    const int32_t *list = lv_obj_get_style_prop(context->widget, context->part, rule->property).ptr;
    if (list != NULL && use_own_sheet(context, &own)) {
        const bool is_column = rule->property == LV_STYLE_GRID_COLUMN_DSC_ARRAY;
        if (has_tracks(list, is_column ? own.block->columns : own.block->rows)) {
            *supplier = own;
        }
    }
    return true;
}

/* Returns false if the widget has no value for the rule. */
static bool find_rule_supplier(const context_t *context, const rule_t *rule, supplier_t *supplier)
{
    lv_style_value_t span;
    switch (rule->type) {
    case NO_VALUE:
        return use_own_sheet(context, supplier);
    case CELL:
        /* The placement never writes a local span, but lv_obj_set_grid_cell always does. */
        if (lv_obj_get_local_style_prop(context->widget, LV_STYLE_GRID_CELL_COLUMN_SPAN, &span, LV_PART_MAIN) !=
            LV_STYLE_RES_FOUND) {
            return use_own_sheet(context, supplier);
        }
        *supplier = (supplier_t){.source = EMP_SOURCE_LOCAL, .widget = context->widget};
        return true;
    case TRACKS:
        return find_tracks_supplier(context, rule, supplier);
    default:
        return find_supplier(context->widget, context->part, rule->property, supplier);
    }
}

/* Reads the value of LVGL in the form that the text needs. */
static lv_style_value_t read_value(const context_t *context, const rule_t *rule)
{
    lv_style_value_t value = lv_obj_get_style_prop(context->widget, context->part, rule->property);
    if (rule->type == CELL) {
        value.num++; /* The first cell of LVGL is 0. */
    } else if (rule->property == LV_STYLE_TEXT_LINE_SPACE) {
        value.num += lv_font_get_line_height(lv_obj_get_style_text_font(context->widget, context->part));
    }
    return value;
}

static void write_value(const context_t *context, const rule_t *rule, const origin_t *origin, emp_style_fact_t *fact)
{
    if (origin->candidate != NULL && !fact->changing) { /* The name of a token is the end of the transition. */
        emp_write_field_text(origin->candidate->kind, emp_style_get_block(&origin->style->style, origin->block),
                             origin->candidate->offset, fact->value, sizeof(fact->value));
    }
    const size_t length = strlen(fact->value);
    const bool is_complete = length > 0U && (rule->kind >= EMP_VALUE_FLOW || rule->type == FONT);
    if (rule->type == NO_VALUE || is_complete) {
        return;
    }
    const lv_opa_t opacity = rule->opacity != LV_STYLE_PROP_INV
                                 ? (lv_opa_t)lv_obj_get_style_prop(context->widget, context->part, rule->opacity).num
                                 : (lv_opa_t)LV_OPA_COVER;
    char text[sizeof(fact->value)];
    emp_write_lvgl_text(rule->kind, read_value(context, rule), opacity, context->scale, text, sizeof(text));
    if (text[0] != '\0') {
        (void)snprintf(fact->value + length, sizeof(fact->value) - length, "%s%s", length > 0U ? ", " : "", text);
    }
}

static const char *name_of(const emp_shared_style_t *style)
{
    return style->style.name != NULL ? style->style.name : "(no name)";
}

/* Returns false if the rule gives no fact for the widget. */
static bool describe_rule(const context_t *context, const rule_t *rule, emp_style_fact_t *fact)
{
    supplier_t supplier;
    origin_t origin = {0};
    if (!is_true(context, rule->condition) || !find_rule_supplier(context, rule, &supplier)) {
        return false;
    }
    if (supplier.source == EMP_SOURCE_STYLE && rule->candidates[0].is_used) {
        const bool is_text = rule->type == TEXT || rule->type == FONT;
        const bool is_found = is_text ? find_text_origin(&supplier, rule, context->part, &origin)
                                      : find_origin(supplier.sheet, supplier.block->states, rule, &origin);
        if (!is_found) {
            return false;
        }
    } else if (supplier.source != EMP_SOURCE_STYLE && rule->type == TEXT && rule->kind != EMP_VALUE_PIXELS) {
        return false; /* LVGL knows only the font. */
    }
    if (supplier.inherited && context->part != LV_PART_MAIN) {
        return false;
    }
    *fact = (emp_style_fact_t){.field = rule->name, .style = "", .source = supplier.source,
                               .inherited = supplier.inherited, .changing = supplier.changing};
    if (rule->opacity != LV_STYLE_PROP_INV && find_transition(context->widget, context->part, rule->opacity) != NULL) {
        fact->changing = true; /* The opacity is a part of the color. */
    }
    if (origin.style != NULL) {
        fact->style = name_of(origin.style);
        fact->block = origin.block;
    }
    write_value(context, rule, &origin, fact);
    return true;
}

/* An opacity from the same source is a part of the color. */
static bool is_part_of_color(const context_t *context, const rule_t *rule)
{
    supplier_t color;
    supplier_t opacity;
    return rule->type == OPACITY && is_true(context, rule->condition) &&
           find_supplier(context->widget, context->part, rule[-1].property, &color) &&
           find_supplier(context->widget, context->part, rule->property, &opacity) && color.source == opacity.source &&
           color.widget == opacity.widget && color.block == opacity.block;
}

static emp_result_t check_arguments(const lv_obj_t *widget, bool has_results)
{
    const emp_result_t result = emp_check_ui_call();
    if (result == EMP_OK && (widget == NULL || !has_results)) {
        emp_log(EMP_LOG_ERROR, "The description of a widget needs the widget and a place for the result.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return result;
}

/* The LVGL functions that read an event or a local style have no const parameter, but they do not change the widget. */
static lv_obj_t *without_const(const lv_obj_t *widget)
{
    return (lv_obj_t *)(uintptr_t)widget;
}

emp_result_t emp_style_describe(const lv_obj_t *widget, lv_part_t part, emp_style_fact_t *facts, size_t capacity,
                                size_t *count)
{
    const emp_result_t check = check_arguments(widget, facts != NULL && count != NULL);
    if (check != EMP_OK) {
        return check;
    }
    const context_t context = make_context(without_const(widget), part);
    *count = 0;
    for (size_t i = 0; i < RULE_COUNT; i++) {
        emp_style_fact_t fact;
        if (is_part_of_color(&context, &rules[i]) || !describe_rule(&context, &rules[i], &fact)) {
            continue;
        }
        if (*count < capacity) {
            facts[*count] = fact;
        }
        (*count)++;
    }
    return *count <= capacity ? EMP_OK : EMP_ERROR_LIMIT_REACHED;
}

emp_result_t emp_style_names(const lv_obj_t *widget, lv_part_t part, const char *names[EMP_STYLES_MAX], size_t *count)
{
    const emp_result_t check = check_arguments(widget, names != NULL && count != NULL);
    if (check != EMP_OK) {
        return check;
    }
    const emp_sheet_t *sheet = emp_style_sheet_of(without_const(widget), part);
    *count = sheet != NULL ? sheet->key.style_count : 0U;
    for (size_t i = 0; i < *count; i++) {
        names[i] = name_of(sheet->key.styles[i]);
    }
    return EMP_OK;
}
