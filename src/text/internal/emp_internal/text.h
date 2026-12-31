/* Fonts and glyph images for the style module and the draw module. */

#ifndef EMP_INTERNAL_TEXT_H
#define EMP_INTERNAL_TEXT_H

#include <empennage/core.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Starts FreeType and loads the Inter font, if the library has it. Only emp_start calls it. */
emp_result_t emp_text_start(const emp_config_t *config);

/* Releases all fonts and stops FreeType. */
void emp_text_stop(void);

/* Writes the LVGL font for a family, a weight from 100 to 900 and a size from 1 to 1024 display pixels. The LVGL
 * software renderer can draw it. The font contains the fallback fonts and a visible replacement character. The face of a
 * fallback font opens when LVGL measures the first character that needs it.
 * Equal arguments give the same pointer, and the pointer is valid until emp_text_stop. For an unknown family, the
 * function writes a warning to the log and uses Inter. If the library has no font (the CMake option EMP_FONT is none), the first
 * font of the app replaces Inter. Before the app adds one, the text has the font of LVGL, and the log has an error. If 1024 different fonts or 256 different faces exist, it writes a
 * warning and gives the most similar font that exists, thus text never disappears.
 * Returns EMP_ERROR_INVALID_ARGUMENT for a weight or a size outside the range. */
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
    bool is_subpixel; /* Each pixel has 3 bytes. false: 1 byte */
    size_t stride;    /* bytes from one row to the next */
    const uint8_t *pixels;
} emp_glyph_image_t;

/* Makes the image of one glyph. The draw module puts it in the glyph texture, thus it calls this function one time for
 * each glyph and format. glyph is gid.index of lv_font_glyph_dsc_t, and font is its resolved_font. The three values
 * font, glyph and format always give the same image until emp_text_stop, thus they are the key of the glyph texture.
 * The pixels are valid until the next call of a function of this module or of LVGL. Returns EMP_ERROR_INVALID_ARGUMENT
 * if emp_text_font did not make the font. For such a font, use lv_font_get_glyph_bitmap. */
emp_result_t emp_text_glyph_image(const lv_font_t *font, uint32_t glyph, emp_glyph_format_t format,
                                  emp_glyph_image_t *image);

typedef struct emp_placed_glyph {
    /* The font that has the glyph. It is NULL only if no font has the character, and emp_text_font did not make the first
     * font or the app has no font. LVGL then draws a rectangle. A font of emp_text_font gives the replacement character. */
    const lv_font_t *font;
    uint32_t glyph;
    uint32_t text_offset;  /* the first byte of the character in the text */
    float x;               /* display pixels from the start of the text */
    float y;
} emp_placed_glyph_t;

/* Changes one line of UTF-8 text into glyphs with their positions. This is the place for a shaping library: version 1
 * makes one glyph for each character and applies kerning. A later version can replace the implementation, and the
 * callers do not change.
 * x is the sum of the widths that LVGL uses, in full pixels, and y is 0. Thus all renderers put a glyph at the same
 * position. font can be each LVGL font. For an invisible character, for example a line end, the glyph has no pixels.
 * count receives the number of glyphs. Returns EMP_ERROR_LIMIT_REACHED if it is larger than capacity. */
emp_result_t emp_text_shape(const lv_font_t *font, const char *text, size_t length, emp_placed_glyph_t *glyphs,
                            size_t capacity, size_t *count);

/* For tests and measurements: returns the number of glyph images that this module made since emp_text_start. A steady
 * frame does not change it. */
uint64_t emp_text_image_count(void);

/* For tests and measurements: returns the number of open faces. A face is one font file with one weight. */
size_t emp_text_face_count(void);

#endif
