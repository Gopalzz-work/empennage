/* The values of the design tokens. */

#include "style_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>

#include <stddef.h>
#include <string.h>

static emp_tokens_t tokens;

/* Compares all tokens that are not colors. */
static bool have_equal_sizes(const emp_tokens_t *first, const emp_tokens_t *second)
{
    /* These members contain only float values, thus no bytes are between them. */
    const size_t start = offsetof(emp_tokens_t, spacing);
    const size_t size = offsetof(emp_tokens_t, shadow) + sizeof(first->shadow) - start;
    return memcmp((const unsigned char *)first + start, (const unsigned char *)second + start, size) == 0 &&
           strcmp(first->font.sans, second->font.sans) == 0 && strcmp(first->font.serif, second->font.serif) == 0 &&
           strcmp(first->font.mono, second->font.mono) == 0;
}

emp_result_t emp_style_set_tokens(const emp_tokens_t *new_tokens)
{
    bool has_only_new_colors = have_equal_sizes(&tokens, new_tokens);
    tokens = *new_tokens;
    emp_transition_stop_all(); /* A transition goes to the old values. */
    for (emp_sheet_t *sheet = emp_sheet_first(); sheet != NULL; sheet = sheet->next) {
        /* The opacity of a color can change the draw size, for example that of a shadow. */
        has_only_new_colors = emp_sheet_refill(sheet) && has_only_new_colors;
    }
    if (has_only_new_colors) {
        emp_style_draw_all();
    } else {
        lv_obj_report_style_change(NULL);
    }
    return EMP_OK;
}

float emp_number(float value)
{
    return value == EMP_ZERO ? 0.0f : value;
}

/* --- Lengths --- */

float emp_token_spacing(void)
{
    return emp_number(tokens.spacing);
}

float emp_token_radius(emp_radius_t radius)
{
    const emp_radius_tokens_t *radii = &tokens.radius;
    const float values[] = {radii->xs, radii->sm, radii->md, radii->lg, radii->xl, radii->xl2, radii->xl3, radii->xl4};
    if (radius.radius < EMP_RADIUS_ID_XS || radius.radius > EMP_RADIUS_ID_4XL) {
        return 0.0f;
    }
    return emp_number(values[radius.radius - EMP_RADIUS_ID_XS]);
}

float emp_token_blur(emp_blur_t blur)
{
    static const float values[] = {0.0f, 4.0f, 8.0f, 12.0f, 16.0f, 24.0f, 40.0f, 64.0f};
    if (blur.blur < EMP_BLUR_ID_NONE || blur.blur > EMP_BLUR_ID_3XL) {
        return 0.0f;
    }
    return values[blur.blur - EMP_BLUR_ID_NONE];
}

emp_shadow_values_t emp_token_shadow(emp_shadow_t shadow)
{
    const emp_shadow_tokens_t *shadows = &tokens.shadow;
    const emp_shadow_values_t *values[] = {&shadows->xs2, &shadows->xs, &shadows->sm, &shadows->md,
                                           &shadows->lg,  &shadows->xl, &shadows->xl2};
    if (shadow.shadow < EMP_SHADOW_ID_2XS || shadow.shadow > EMP_SHADOW_ID_2XL) {
        return (emp_shadow_values_t){0};
    }
    const emp_shadow_values_t *value = values[shadow.shadow - EMP_SHADOW_ID_2XS];
    return (emp_shadow_values_t){
        .offset_x = emp_number(value->offset_x),
        .offset_y = emp_number(value->offset_y),
        .blur = emp_number(value->blur),
        .spread = emp_number(value->spread),
        .opacity = emp_number(value->opacity),
    };
}

/* --- Text --- */

emp_text_metrics_t emp_token_text_size(emp_text_size_t text_size)
{
    const emp_text_tokens_t *text = &tokens.text;
    const emp_text_metrics_t values[] = {text->xs,  text->sm,  text->base, text->lg,  text->xl,  text->xl2, text->xl3,
                                         text->xl4, text->xl5, text->xl6,  text->xl7, text->xl8, text->xl9};
    if (text_size.text_size < EMP_TEXT_ID_XS || text_size.text_size > EMP_TEXT_ID_9XL) {
        return (emp_text_metrics_t){0};
    }
    const emp_text_metrics_t value = values[text_size.text_size - EMP_TEXT_ID_XS];
    return (emp_text_metrics_t){.size = emp_number(value.size), .line_height = emp_number(value.line_height)};
}

float emp_token_leading(emp_leading_t leading)
{
    static const float values[] = {1.0f, 1.25f, 1.375f, 1.5f, 1.625f, 2.0f};
    if (leading.leading < EMP_LEADING_ID_NONE || leading.leading > EMP_LEADING_ID_LOOSE) {
        return 0.0f;
    }
    return values[leading.leading - EMP_LEADING_ID_NONE];
}

float emp_token_tracking(emp_tracking_t tracking)
{
    static const float values[] = {-0.05f, -0.025f, 0.0f, 0.025f, 0.05f, 0.1f};
    if (tracking.tracking < EMP_TRACKING_ID_TIGHTER || tracking.tracking > EMP_TRACKING_ID_WIDEST) {
        return 0.0f;
    }
    return values[tracking.tracking - EMP_TRACKING_ID_TIGHTER];
}

const char *emp_token_font(emp_font_t font)
{
    switch (font.font) {
    case EMP_FONT_ID_SERIF:
        return tokens.font.serif;
    case EMP_FONT_ID_MONO:
        return tokens.font.mono;
    default:
        return tokens.font.sans;
    }
}

/* --- Colors --- */

/* Returns NULL if the color is not a token of the theme. */
static const emp_color_t *find_theme_color(uint32_t color)
{
    /* In the order of emp_color_id_t */
    static const emp_color_t *const colors[] = {
        &tokens.color.background,  &tokens.color.foreground,           &tokens.color.card,
        &tokens.color.card_foreground, &tokens.color.popover,          &tokens.color.popover_foreground,
        &tokens.color.primary,     &tokens.color.primary_foreground,   &tokens.color.secondary,
        &tokens.color.secondary_foreground, &tokens.color.muted,       &tokens.color.muted_foreground,
        &tokens.color.accent,      &tokens.color.accent_foreground,    &tokens.color.danger,
        &tokens.color.danger_foreground, &tokens.color.border,         &tokens.color.input,
        &tokens.color.ring,        &tokens.color.selection,            &tokens.color.overlay,
    };
    _Static_assert(sizeof(colors) / sizeof(colors[0]) == EMP_COLOR_ID_OVERLAY - EMP_COLOR_ID_BACKGROUND + 1,
                   "Each color token has a place in the table.");
    if (color < EMP_COLOR_ID_BACKGROUND || color > EMP_COLOR_ID_OVERLAY) {
        return NULL;
    }
    return colors[color - EMP_COLOR_ID_BACKGROUND];
}

static float opacity_of(emp_color_t color)
{
    return color.opacity == 0U ? 1.0f : (float)LV_MIN(color.opacity, 100) / 100.0f;
}

/* Returns false if the color has no fixed RGB value. */
static bool find_rgb(emp_color_t color, uint32_t *rgb)
{
    switch (color.color) {
    case EMP_COLOR_ID_RGB:
        *rgb = color.rgb;
        return true;
    case EMP_COLOR_ID_BLACK:
        *rgb = 0x000000;
        return true;
    case EMP_COLOR_ID_WHITE:
        *rgb = 0xFFFFFF;
        return true;
    default:
        return emp_palette_find(color.color, rgb);
    }
}

/* Mixes the foreground color of the theme into the color. */
static uint32_t mix_rgb(uint32_t rgb, uint8_t percent)
{
    uint32_t foreground = 0;
    if (percent == 0U || !find_rgb(tokens.color.foreground, &foreground)) {
        return rgb;
    }
    const uint32_t part = LV_MIN(percent, 100U);
    uint32_t result = 0;
    for (uint32_t shift = 0; shift <= 16U; shift += 8U) {
        const uint32_t channel = (rgb >> shift & 0xFFU) * (100U - part) + (foreground >> shift & 0xFFU) * part;
        result |= (channel + 50U) / 100U << shift;
    }
    return result;
}

emp_result_t emp_color_value(emp_color_t color, lv_color32_t *value)
{
    const emp_color_t *token = find_theme_color(color.color);
    const emp_color_t fixed = token != NULL ? *token : color;
    uint32_t rgb = 0;
    float opacity = opacity_of(color);
    if (fixed.color == EMP_COLOR_ID_TRANSPARENT) {
        opacity = 0.0f;
    } else if (!find_rgb(fixed, &rgb)) {
        emp_log(EMP_LOG_ERROR, "The number %u is not a color.", (unsigned int)color.color);
        return EMP_ERROR_INVALID_ARGUMENT;
    } else if (token != NULL) {
        opacity *= opacity_of(fixed);
    }
    if (opacity > 0.0f) {
        rgb = mix_rgb(rgb, color.mix);
    }
    *value = lv_color32_make((uint8_t)(rgb >> 16U & 0xFFU), (uint8_t)(rgb >> 8U & 0xFFU), (uint8_t)(rgb & 0xFFU),
                             (uint8_t)(opacity * 255.0f + 0.5f));
    return EMP_OK;
}

emp_result_t emp_color_resolve(emp_color_t color, lv_color32_t *value)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (value == NULL) {
        emp_log(EMP_LOG_ERROR, "emp_color_resolve needs a place for the value.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return emp_color_value(color, value);
}

lv_color32_t emp_token_color(emp_color_t color)
{
    lv_color32_t value = {0};
    (void)emp_color_value(color, &value); /* After an error, the value is transparent black. */
    return value;
}
