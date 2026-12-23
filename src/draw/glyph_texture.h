/* The glyph texture has the images of the glyphs. Each image is made one time and then stays on the GPU. */

#ifndef EMP_GLYPH_TEXTURE_H
#define EMP_GLYPH_TEXTURE_H

#include "draw_private.h"

#include <emp_internal/text.h>

/* The key of an image. A second format gets its own pages, because its pixels have a different size. */
typedef struct emp_glyph_key {
    const lv_font_t *font;
    uint32_t glyph;
    emp_glyph_format_t format;
} emp_glyph_key_t;

/* An image in the texture. left and top are those of emp_glyph_image_t. */
typedef struct emp_texture_glyph {
    emp_gpu_texture_t *texture;
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    int32_t left;
    int32_t top;
} emp_texture_glyph_t;

emp_result_t emp_glyph_texture_start(void);
void emp_glyph_texture_stop(void);

/* Returns NULL if the caller must make the image and call emp_glyph_texture_add. The result is valid until the next call
 * of emp_glyph_texture_add. */
const emp_texture_glyph_t *emp_glyph_texture_find(const emp_glyph_key_t *key);

/* Copies an image into the texture. If this is necessary, the function ends the pass, and the caller must resume it.
 *
 * is_permanent is false if the app can delete the font: a new font can then have the same address, thus the key is not
 * sufficient. For such an image, emp_glyph_texture_find returns NULL until the first call of this function in each
 * frame. The function compares the image with the one in the texture, and copies it only if it is different.
 *
 * A full texture loses its oldest page, also if the active frame uses it: the end of the pass records the glyphs that
 * wait, and the GPU module keeps the page until the GPU completed the frame. */
emp_result_t emp_glyph_texture_add(emp_draw_frame_t *frame, const emp_glyph_key_t *key, const emp_glyph_image_t *image,
                                   bool is_permanent);

/* Call it at the end of each frame. */
void emp_glyph_texture_end_frame(void);

#endif
