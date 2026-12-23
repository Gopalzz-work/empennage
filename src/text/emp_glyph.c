#include <emp_internal/text.h>

emp_result_t emp_text_glyph_image(const lv_font_t *font, uint32_t glyph, emp_glyph_format_t format,
                                  emp_glyph_image_t *image)
{
    (void)font;
    (void)glyph;
    (void)format;
    *image = (emp_glyph_image_t){0};
    return EMP_ERROR_NOT_SUPPORTED;
}
