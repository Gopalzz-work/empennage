#include <emp_internal/text.h>

emp_result_t emp_text_start(const emp_config_t *config)
{
    (void)config;
    return EMP_OK;
}

void emp_text_stop(void)
{
}

emp_result_t emp_text_font(const char *family, uint32_t weight, int32_t size, const lv_font_t **font)
{
    (void)family;
    (void)weight;
    (void)size;
    *font = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_text_shape(const lv_font_t *font, const char *text, size_t length, emp_placed_glyph_t *glyphs,
                            size_t capacity, size_t *count)
{
    (void)font;
    (void)text;
    (void)length;
    (void)glyphs;
    (void)capacity;
    *count = 0;
    return EMP_ERROR_NOT_SUPPORTED;
}
