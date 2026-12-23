/* Fonts and glyph images for the style module and the draw module. */

#ifndef EMP_INTERNAL_TEXT_H
#define EMP_INTERNAL_TEXT_H

#include <empennage/core.h>
#include <lvgl.h>
#include <stddef.h>
#include <stdint.h>

/* Starts FreeType and loads the Inter font. Only emp_start calls it. */
emp_result_t emp_text_start(const emp_config_t *config);

/* Releases all fonts and stops FreeType. */
void emp_text_stop(void);

/* Writes the LVGL font for a family, a weight from 100 to 900 and a size in display pixels. The LVGL software renderer
 * can draw it. The font contains the fallback fonts and a visible replacement character.
 * Equal arguments give the same pointer, and the pointer is valid until emp_text_stop. For an unknown family, the
 * function writes a warning to the log and uses Inter. */
emp_result_t emp_text_font(const char *family, uint32_t weight, int32_t size, const lv_font_t **font);

typedef enum emp_glyph_format {
    EMP_GLYPH_GRAYSCALE,    /* 1 byte for each pixel */
    EMP_GLYPH_SUBPIXEL_RGB, /* 3 bytes for each pixel: the coverage of the red, green and blue parts */
    EMP_GLYPH_SUBPIXEL_BGR  /* The same bytes, but for a monitor with the order blue, green, red */
} emp_glyph_format_t;

typedef struct emp_glyph_image {
    int32_t left; /* from the pen position to the left edge of the image, in display pixels */
    int32_t top;  /* from the baseline up to the top edge */
    uint32_t width; /* pixels. A space has the size 0 x 0. */
    uint32_t height;
    size_t stride; /* bytes from one row to the next */
    const uint8_t *pixels;
} emp_glyph_image_t;

/* Makes the image of one glyph. The draw module puts it in the glyph texture, thus it calls this function one time for
 * each glyph. glyph is gid.index of lv_font_glyph_dsc_t, and font is its resolved_font. The pixels are valid until the
 * next call. Returns EMP_ERROR_INVALID_ARGUMENT if emp_text_font did not make the font. For such a font, use
 * lv_font_get_glyph_bitmap. */
emp_result_t emp_text_glyph_image(const lv_font_t *font, uint32_t glyph, emp_glyph_format_t format,
                                  emp_glyph_image_t *image);

typedef struct emp_placed_glyph {
    const lv_font_t *font; /* the font that has the glyph: the first font or a fallback font */
    uint32_t glyph;
    uint32_t text_offset;  /* the first byte of the character in the text */
    float x;               /* display pixels from the start of the text */
    float y;
} emp_placed_glyph_t;

/* Changes one line of UTF-8 text into glyphs with their positions. This is the place for a shaping library: version 1
 * makes one glyph for each character and applies kerning. A later version can replace the implementation, and the
 * callers do not change.
 * count receives the number of glyphs. Returns EMP_ERROR_LIMIT_REACHED if it is larger than capacity. */
emp_result_t emp_text_shape(const lv_font_t *font, const char *text, size_t length, emp_placed_glyph_t *glyphs,
                            size_t capacity, size_t *count);

#endif
