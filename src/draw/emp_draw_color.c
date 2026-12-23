/* The colors of a shape */

#include "draw_private.h"

static void write_color(uint8_t bytes[4], lv_color_t color, uint32_t opa)
{
    bytes[0] = color.red;
    bytes[1] = color.green;
    bytes[2] = color.blue;
    bytes[3] = emp_draw_opacity(opa);
}

uint8_t emp_draw_opacity(uint32_t opa)
{
    return opa >= LV_OPA_MAX ? (uint8_t)LV_OPA_COVER : (uint8_t)opa;
}

emp_draw_color_t emp_draw_plain_color(lv_color_t color, lv_opa_t opa)
{
    emp_draw_color_t result = {0};
    write_color(result.start, color, opa);
    write_color(result.end, color, opa);
    return result;
}

/* Returns the center of the pixel that gets the pure color. The software renderer of LVGL calculates it the same way.
 * position is a number from 0 to 255. */
static float stop_center(int32_t origin, int32_t size, uint8_t position)
{
    return (float)(origin + size * position / 256) + 0.5f;
}

bool emp_draw_gradient(const lv_grad_dsc_t *gradient, const lv_area_t *area, lv_opa_t opa, emp_draw_color_t *color)
{
    const bool is_horizontal = gradient->dir == LV_GRAD_DIR_HOR;
    if (!is_horizontal && gradient->dir != LV_GRAD_DIR_VER) {
        emp_draw_unsupported("a gradient that is not horizontal or vertical");
        return false;
    }
    if (gradient->stops_count != 2U) {
        emp_draw_unsupported("a gradient that does not have two colors");
        return false;
    }
    const lv_grad_stop_t *first = &gradient->stops[0];
    const lv_grad_stop_t *last = &gradient->stops[1];
    *color = (emp_draw_color_t){0};
    write_color(color->start, first->color, LV_OPA_MIX2(first->opa, opa));
    write_color(color->end, last->color, LV_OPA_MIX2(last->opa, opa));

    const int32_t origin = is_horizontal ? area->x1 : area->y1;
    const int32_t size = is_horizontal ? lv_area_get_width(area) : lv_area_get_height(area);
    const float start = stop_center(origin, size, first->frac);
    const float end = stop_center(origin, size, last->frac);
    /* Two colors at the same position make a sharp line. */
    const float slope = end > start ? 1.0f / (end - start) : 1.0f;
    color->gradient[is_horizontal ? 0 : 1] = slope;
    color->gradient[2] = -start * slope;
    return true;
}
