/* Tools for the tests of fonts: plain LVGL labels with a font of the text module. */

#ifndef TEXT_TEST_H
#define TEXT_TEST_H

#include <empennage/testkit.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Starts a white window without space at its edges. */
void start_text_app(int32_t width, int32_t height, float scale);

/* Returns a font. A failure is a failed check. */
const lv_font_t *get_font(const char *family, uint32_t weight, int32_t size);

/* Makes a black label at a position in display pixels. */
lv_obj_t *add_label(const char *text, const lv_font_t *font, int32_t x, int32_t y);

/* Returns the width of a text without line breaks, as LVGL measures it. */
int32_t measure(const char *text, const lv_font_t *font);

/* Returns the path of a file in tests/fonts. The text is valid until the next call. */
const char *font_path(const char *name);

/* Adds a file of tests/fonts. */
emp_result_t add_font_file(const char *family, const char *name, bool fallback);

/* Reads a file. The caller releases the data with free. */
uint8_t *read_file(const char *path, size_t *size);

#endif
