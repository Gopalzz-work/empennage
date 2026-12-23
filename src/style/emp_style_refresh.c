/* Which state changes need more than LVGL does.
 *
 * LVGL refreshes only the draw size of a widget if the LVGL styles of the states contain a shadow or an outline, but no
 * padding, size or border width. A new margin or font then has no effect on the layout. Each block of a sheet contains
 * all joined values, thus this occurs for each widget with a shadow. emp_style.c refreshes the widget for the states
 * that this file finds. */

#include "style_private.h"

/* LVGL calculates the layout again for a style that contains one of these properties. See lv_obj_style_state_compare. */
static const lv_style_prop_t layout_properties[] = {
    LV_STYLE_PAD_TOP,    LV_STYLE_PAD_BOTTOM,  LV_STYLE_PAD_LEFT,    LV_STYLE_PAD_RIGHT,
    LV_STYLE_PAD_COLUMN, LV_STYLE_PAD_ROW,     LV_STYLE_LAYOUT,      LV_STYLE_TRANSLATE_X,
    LV_STYLE_TRANSLATE_Y, LV_STYLE_WIDTH,      LV_STYLE_HEIGHT,      LV_STYLE_MIN_WIDTH,
    LV_STYLE_MAX_WIDTH,  LV_STYLE_MIN_HEIGHT,  LV_STYLE_MAX_HEIGHT,  LV_STYLE_BORDER_WIDTH,
};

/* Without a layout property, LVGL refreshes only the draw size for one of these. */
static const lv_style_prop_t draw_size_properties[] = {
    LV_STYLE_OUTLINE_OPA, LV_STYLE_OUTLINE_PAD,     LV_STYLE_OUTLINE_WIDTH,   LV_STYLE_SHADOW_WIDTH,
    LV_STYLE_SHADOW_OPA,  LV_STYLE_SHADOW_OFFSET_X, LV_STYLE_SHADOW_OFFSET_Y, LV_STYLE_SHADOW_SPREAD,
};

static bool has_property(const lv_style_t *style, const lv_style_prop_t *properties, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        lv_style_value_t value;
        if (lv_style_get_prop(style, properties[i], &value) == LV_STYLE_RES_FOUND) {
            return true;
        }
    }
    return false;
}

static bool gets_draw_size_only(const lv_style_t *style)
{
    return has_property(style, draw_size_properties, sizeof(draw_size_properties) / sizeof(draw_size_properties[0])) &&
           !has_property(style, layout_properties, sizeof(layout_properties) / sizeof(layout_properties[0]));
}

static bool is_property_equal(const lv_style_t *first, const lv_style_t *second, lv_style_prop_t property)
{
    lv_style_value_t first_value;
    lv_style_value_t second_value;
    const bool in_first = lv_style_get_prop(first, property, &first_value) == LV_STYLE_RES_FOUND;
    const bool in_second = lv_style_get_prop(second, property, &second_value) == LV_STYLE_RES_FOUND;
    if (!in_first || !in_second) {
        return in_first == in_second;
    }
    /* A color does not change the layout, thus each value here is a font or a number. */
    return property == LV_STYLE_TEXT_FONT ? first_value.ptr == second_value.ptr : first_value.num == second_value.num;
}

static bool has_equal_layout(const lv_style_t *first, const lv_style_t *second)
{
    /* The properties that emp_grid_place.c registers come after those of LVGL. */
    const uint32_t end = LV_STYLE_NUM_BUILT_IN_PROPS + (uint32_t)lv_style_get_num_custom_props();
    for (uint32_t i = LV_STYLE_PROP_INV + 1U; i < end; i++) {
        const lv_style_prop_t property = (lv_style_prop_t)i;
        if (lv_style_prop_has_flag(property, LV_STYLE_PROP_FLAG_LAYOUT_UPDATE) &&
            !is_property_equal(first, second, property)) {
            return false;
        }
    }
    return true;
}

static const lv_style_t *find_style(const emp_sheet_t *sheet, unsigned int states)
{
    for (size_t i = 0; i < sheet->block_count; i++) {
        if ((unsigned int)sheet->blocks[i].states == states) {
            return &sheet->blocks[i].style;
        }
    }
    return NULL;
}

lv_state_t emp_sheet_refresh_states(const emp_sheet_t *sheet)
{
    static const lv_state_t states[] = {LV_STATE_HOVERED, LV_STATE_FOCUS_KEY, LV_STATE_PRESSED, LV_STATE_DISABLED};
    unsigned int result = 0;
    for (size_t i = 0; i < sheet->block_count; i++) {
        const emp_sheet_block_t *block = &sheet->blocks[i];
        if (!gets_draw_size_only(&block->style)) {
            continue;
        }
        for (size_t k = 0; k < sizeof(states) / sizeof(states[0]); k++) {
            const unsigned int with = (unsigned int)block->states;
            const unsigned int without = with & ~(unsigned int)states[k];
            const lv_style_t *other = without != with ? find_style(sheet, without) : NULL;
            if (other != NULL && !has_equal_layout(&block->style, other)) {
                result |= (unsigned int)states[k];
            }
        }
    }
    return (lv_state_t)result;
}
