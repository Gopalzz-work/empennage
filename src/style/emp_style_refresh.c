/* Which state changes need more than LVGL does.
 *
 * LVGL does not always refresh a widget after a state change:
 * - If the LVGL styles of the states contain a shadow or an outline, but no padding, size or border width, LVGL refreshes
 *   only the draw size. A new margin or font then has no effect on the layout. Each block of a sheet contains all joined
 *   values, thus this occurs for each widget with a shadow.
 * - If LVGL did not draw the widget yet, it refreshes neither the layout nor, for most styles, the draw size. The focus
 *   ring of a new widget is then cut.
 * emp_style.c refreshes the widget for the states that this file finds. */

#include "style_private.h"

static bool is_property_equal(const lv_style_t *first, const lv_style_t *second, lv_style_prop_t property)
{
    lv_style_value_t first_value;
    lv_style_value_t second_value;
    const bool in_first = lv_style_get_prop(first, property, &first_value) == LV_STYLE_RES_FOUND;
    const bool in_second = lv_style_get_prop(second, property, &second_value) == LV_STYLE_RES_FOUND;
    if (!in_first || !in_second) {
        return in_first == in_second;
    }
    /* A color does not change a size, thus each value here is a font or a number. */
    return property == LV_STYLE_TEXT_FONT ? first_value.ptr == second_value.ptr : first_value.num == second_value.num;
}

/* Compares the layout and the draw size. */
static bool has_equal_size(const lv_style_t *first, const lv_style_t *second)
{
    /* The properties that emp_grid_place.c registers come after those of LVGL. */
    const uint32_t end = LV_STYLE_NUM_BUILT_IN_PROPS + (uint32_t)lv_style_get_num_custom_props();
    for (uint32_t i = LV_STYLE_PROP_INV + 1U; i < end; i++) {
        const lv_style_prop_t property = (lv_style_prop_t)i;
        const bool changes_size = lv_style_prop_has_flag(property, LV_STYLE_PROP_FLAG_LAYOUT_UPDATE) ||
                                  lv_style_prop_has_flag(property, LV_STYLE_PROP_FLAG_EXT_DRAW_UPDATE);
        if (changes_size && !is_property_equal(first, second, property)) {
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
        for (size_t k = 0; k < sizeof(states) / sizeof(states[0]); k++) {
            const unsigned int with = (unsigned int)block->states;
            const unsigned int without = with & ~(unsigned int)states[k];
            const lv_style_t *other = without != with ? find_style(sheet, without) : NULL;
            if (other != NULL && !has_equal_size(&block->style, other)) {
                result |= (unsigned int)states[k];
            }
        }
    }
    return (lv_state_t)result;
}
