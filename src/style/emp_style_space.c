/* Padding and margin. */

#include "style_private.h"

/* Returns the strongest value that is set: for one side, then for two sides, then for all sides. */
static float strongest(float one_side, float two_sides, float all_sides)
{
    if (one_side != 0.0f) {
        return one_side;
    }
    return two_sides != 0.0f ? two_sides : all_sides;
}

typedef struct side {
    float steps; /* 0: not set */
    lv_style_prop_t property;
} side_t;

void emp_write_space(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    const emp_style_values_t *v = values;
    const side_t sides[] = {
        {strongest(v->pad_t, v->pad_y, v->pad), LV_STYLE_PAD_TOP},
        {strongest(v->pad_r, v->pad_x, v->pad), LV_STYLE_PAD_RIGHT},
        {strongest(v->pad_b, v->pad_y, v->pad), LV_STYLE_PAD_BOTTOM},
        {strongest(v->pad_l, v->pad_x, v->pad), LV_STYLE_PAD_LEFT},
        {strongest(v->margin_t, v->margin_y, v->margin), LV_STYLE_MARGIN_TOP},
        {strongest(v->margin_r, v->margin_x, v->margin), LV_STYLE_MARGIN_RIGHT},
        {strongest(v->margin_b, v->margin_y, v->margin), LV_STYLE_MARGIN_BOTTOM},
        {strongest(v->margin_l, v->margin_x, v->margin), LV_STYLE_MARGIN_LEFT},
    };
    for (size_t i = 0; i < sizeof(sides) / sizeof(sides[0]); i++) {
        if (sides[i].steps != 0.0f) {
            lv_style_set_prop(style, sides[i].property, (lv_style_value_t){.num = emp_steps(key, sides[i].steps)});
        }
    }
}
