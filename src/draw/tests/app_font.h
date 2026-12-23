/* A font that an app makes itself, thus the text module does not know it. Its glyphs are simple bars. */

#ifndef APP_FONT_H
#define APP_FONT_H

#include <lvgl.h>
#include <stdint.h>

enum { APP_FONT_CELL = 40 }; /* pixels. The width and the height of a letter, without the empty part of its image. */

typedef struct app_font {
    lv_font_t lvgl;
    int32_t image_size; /* pixels. An image is APP_FONT_CELL or larger, and only the first cell has bars. */
    int32_t bar_height;
    int32_t shift;      /* the distance from the start of a letter to its image */
} app_font_t;

/* Fills all members of font->lvgl. The letters start at 'A'. Letter n has an upper bar with the length 5 * (n % 6 + 1),
 * and a lower bar with the length 5 * (n / 6 + 1). */
void app_font_init(app_font_t *font);

#endif
