/* Text. */

#include "style_private.h"

#include <emp_internal/text.h>

bool emp_text_equal(emp_text_values_t first, emp_text_values_t second)
{
    return first.font.font == second.font.font && first.weight.weight == second.weight.weight &&
           first.text_size.text_size == second.text_size.text_size && first.leading.leading == second.leading.leading &&
           first.tracking.tracking == second.tracking.tracking;
}

emp_text_values_t emp_text_join(emp_text_values_t inherited, const emp_style_values_t *values)
{
    emp_text_values_t text = inherited;
    if (values->font.font != 0U) {
        text.font = values->font;
    }
    if (values->weight.weight != 0U) {
        text.weight = values->weight;
    }
    if (values->text_size.text_size != 0U) {
        text.text_size = values->text_size;
        text.leading = (emp_leading_t){0}; /* A text size has its own line height. */
    }
    if (values->leading.leading != 0U) {
        text.leading = values->leading;
    }
    if (values->tracking.tracking != 0U) {
        text.tracking = values->tracking;
    }
    return text;
}

static const lv_font_t *find_font(emp_text_values_t text, int32_t size)
{
    const uint32_t weight =
        text.weight.weight != 0U ? (text.weight.weight - EMP_WEIGHT_ID_THIN + 1U) * 100U : 400U;
    const lv_font_t *font = NULL;
    const emp_result_t result = emp_text_font(emp_token_font(text.font), weight, size, &font);
    return result == EMP_OK && font != NULL ? font : LV_FONT_DEFAULT;
}

/* Writes the font, the space between the lines and the space between the letters, because each one needs the others. */
static void write_font(const emp_sheet_key_t *key, emp_text_values_t text, lv_style_t *style)
{
    const emp_text_size_t base = EMP_TEXT_BASE;
    const emp_text_metrics_t metrics = emp_token_text_size(text.text_size.text_size != 0U ? text.text_size : base);
    const lv_font_t *font = find_font(text, LV_MAX(emp_pixels(key, metrics.size), 1));
    const float line_height =
        text.leading.leading != 0U ? metrics.size * emp_token_leading(text.leading) : metrics.line_height;
    lv_style_set_text_font(style, font);
    lv_style_set_text_line_space(style, emp_pixels(key, line_height) - lv_font_get_line_height(font));
    lv_style_set_text_letter_space(style, emp_pixels(key, metrics.size * emp_token_tracking(text.tracking)));
}

static lv_text_decor_t decoration_of(emp_decoration_t decoration)
{
    switch (decoration) {
    case EMP_UNDERLINE:
        return LV_TEXT_DECOR_UNDERLINE;
    case EMP_LINE_THROUGH:
        return LV_TEXT_DECOR_STRIKETHROUGH;
    default:
        return LV_TEXT_DECOR_NONE;
    }
}

static lv_text_align_t alignment_of(emp_text_align_t alignment)
{
    switch (alignment) {
    case EMP_TEXT_CENTER:
        return LV_TEXT_ALIGN_CENTER;
    case EMP_TEXT_RIGHT:
        return LV_TEXT_ALIGN_RIGHT;
    default:
        return LV_TEXT_ALIGN_LEFT;
    }
}

void emp_write_text(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    if (values->text_color.color != 0U) {
        const lv_color32_t color = emp_token_color(values->text_color);
        lv_style_set_text_color(style, lv_color_make(color.red, color.green, color.blue));
        lv_style_set_text_opa(style, color.alpha);
    }
    if (values->text_align != EMP_TEXT_ALIGN_UNSET) {
        lv_style_set_text_align(style, alignment_of(values->text_align));
    }
    if (values->decoration != EMP_DECORATION_UNSET) {
        lv_style_set_text_decor(style, decoration_of(values->decoration));
    }
    const bool has_font_field = values->font.font != 0U || values->weight.weight != 0U ||
                                values->text_size.text_size != 0U || values->leading.leading != 0U ||
                                values->tracking.tracking != 0U;
    if (has_font_field) {
        write_font(key, emp_text_join(key->inherited, values), style);
    }
}
