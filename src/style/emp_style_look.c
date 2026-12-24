/* Background, border, outline and effects. */

#include "style_private.h"

static lv_color_t color_of(lv_color32_t color)
{
    return lv_color_make(color.red, color.green, color.blue);
}

static lv_opa_t opacity_of(float percent)
{
    return (lv_opa_t)(emp_number(percent) * 255.0f / 100.0f + 0.5f);
}

/* A line does not disappear at a small display scale. */
static int32_t line_width(const emp_sheet_key_t *key, float logical_pixels)
{
    const int32_t width = emp_pixels(key, logical_pixels);
    return emp_number(logical_pixels) > 0.0f ? LV_MAX(width, 1) : 0;
}

/* --- Background --- */

/* LVGL mixes the colors and the opacities separately. A transparent end thus gets the color of the other end, as in
 * CSS. Otherwise the middle of the gradient is too dark. */
static void write_gradient(const emp_style_values_t *values, lv_style_t *style)
{
    const lv_color32_t none = {0};
    lv_color32_t from = values->from.color != 0U ? emp_token_color(values->from) : none;
    lv_color32_t to = values->to.color != 0U ? emp_token_color(values->to) : none;
    if (from.alpha == 0U) {
        from = to;
        from.alpha = 0;
    } else if (to.alpha == 0U) {
        to = from;
        to.alpha = 0;
    }
    const bool is_reversed = values->gradient == EMP_GRADIENT_TO_LEFT || values->gradient == EMP_GRADIENT_TO_TOP;
    const bool is_horizontal = values->gradient == EMP_GRADIENT_TO_LEFT || values->gradient == EMP_GRADIENT_TO_RIGHT;
    const lv_color32_t start = is_reversed ? to : from;
    const lv_color32_t end = is_reversed ? from : to;
    lv_style_set_bg_opa(style, LV_OPA_COVER);
    lv_style_set_bg_color(style, color_of(start));
    lv_style_set_bg_main_opa(style, start.alpha);
    lv_style_set_bg_grad_color(style, color_of(end));
    lv_style_set_bg_grad_opa(style, end.alpha);
    lv_style_set_bg_grad_dir(style, is_horizontal ? LV_GRAD_DIR_HOR : LV_GRAD_DIR_VER);
}

static void write_background(const emp_style_values_t *values, lv_style_t *style)
{
    if (values->gradient > EMP_GRADIENT_NONE) {
        write_gradient(values, style);
        return;
    }
    if (values->gradient == EMP_GRADIENT_NONE) {
        lv_style_set_bg_grad_dir(style, LV_GRAD_DIR_NONE);
    }
    if (values->bg.color != 0U) {
        const lv_color32_t color = emp_token_color(values->bg);
        lv_style_set_bg_color(style, color_of(color));
        lv_style_set_bg_opa(style, color.alpha);
    }
}

/* --- Lines --- */

static lv_border_side_t border_side_of(emp_sides_t sides)
{
    const unsigned int flags = (unsigned int)sides;
    unsigned int result = LV_BORDER_SIDE_NONE;
    result |= (flags & EMP_SIDE_TOP) != 0U ? LV_BORDER_SIDE_TOP : 0U;
    result |= (flags & EMP_SIDE_RIGHT) != 0U ? LV_BORDER_SIDE_RIGHT : 0U;
    result |= (flags & EMP_SIDE_BOTTOM) != 0U ? LV_BORDER_SIDE_BOTTOM : 0U;
    result |= (flags & EMP_SIDE_LEFT) != 0U ? LV_BORDER_SIDE_LEFT : 0U;
    return (lv_border_side_t)result;
}

static void write_border(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    if (values->border != 0.0f) {
        lv_style_set_border_width(style, line_width(key, values->border));
    }
    if (values->border_sides != EMP_SIDES_UNSET) {
        lv_style_set_border_side(style, border_side_of(values->border_sides));
    }
    if (values->border_color.color != 0U) {
        const lv_color32_t color = emp_token_color(values->border_color);
        lv_style_set_border_color(style, color_of(color));
        lv_style_set_border_opa(style, color.alpha);
    }
}

static void write_outline(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    if (values->outline != 0.0f) {
        lv_style_set_outline_width(style, line_width(key, values->outline));
    }
    if (values->outline_offset != 0.0f) {
        lv_style_set_outline_pad(style, emp_pixels(key, values->outline_offset));
    }
    if (values->outline_color.color != 0U) {
        const lv_color32_t color = emp_token_color(values->outline_color);
        lv_style_set_outline_color(style, color_of(color));
        lv_style_set_outline_opa(style, color.alpha);
    }
}

/* --- Effects --- */

static void write_shadow(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    if (values->shadow.shadow == 0U) {
        return; /* As in CSS, a color alone shows no shadow. */
    }
    if (values->shadow.shadow == EMP_SHADOW_ID_NONE) {
        lv_style_set_shadow_width(style, 0);
        return;
    }
    const emp_shadow_values_t shadow = emp_token_shadow(values->shadow);
    /* The blur of CSS goes outside and inside by its full length, and the width of LVGL is the sum. LVGL draws no
     * shadow with a width of 0. A width of 1 is a shadow without blur. */
    lv_style_set_shadow_width(style, LV_MAX(2 * emp_pixels(key, shadow.blur), 1));
    lv_style_set_shadow_offset_x(style, emp_pixels(key, shadow.offset_x));
    lv_style_set_shadow_offset_y(style, emp_pixels(key, shadow.offset_y));
    lv_style_set_shadow_spread(style, emp_pixels(key, shadow.spread));
    if (values->shadow_color.color != 0U) {
        const lv_color32_t color = emp_token_color(values->shadow_color);
        lv_style_set_shadow_color(style, color_of(color));
        lv_style_set_shadow_opa(style, color.alpha);
    } else {
        lv_style_set_shadow_color(style, lv_color_black());
        lv_style_set_shadow_opa(style, opacity_of(shadow.opacity));
    }
}

static void write_opacity(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    if (values->opacity == 0.0f) {
        return;
    }
    if (key->is_main_part) {
        /* LVGL draws the widget and its children into one image first, as CSS does. Overlapping children stay
         * correct. */
        lv_style_set_opa_layered(style, opacity_of(values->opacity));
    } else {
        lv_style_set_opa(style, opacity_of(values->opacity));
    }
}

static void write_shape(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    if (values->radius.radius == EMP_RADIUS_ID_FULL) {
        lv_style_set_radius(style, LV_RADIUS_CIRCLE);
    } else if (values->radius.radius != 0U) {
        lv_style_set_radius(style, emp_pixels(key, emp_token_radius(values->radius)));
    }
    if (values->clip != EMP_CLIP_UNSET) {
        lv_style_set_clip_corner(style, values->clip == EMP_CLIP_ROUNDED);
    }
}

void emp_write_look(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    write_background(values, style);
    write_shape(key, values, style);
    write_border(key, values, style);
    write_outline(key, values, style);
    write_shadow(key, values, style);
    write_opacity(key, values, style);
    if (values->backdrop_blur.blur != 0U) {
        lv_style_set_blur_radius(style, emp_pixels(key, emp_token_blur(values->backdrop_blur)));
        lv_style_set_blur_backdrop(style, true);
    }
}
