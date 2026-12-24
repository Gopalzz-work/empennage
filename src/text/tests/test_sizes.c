/* The font sizes of Tailwind at the usual display scales. */

#include "text_test.h"

#include <stdio.h>

/* xs, sm, base, lg, xl, 2xl, 3xl and 4xl in logical pixels */
static const int32_t small_sizes[] = {12, 14, 16, 18, 20, 24, 30, 36};
static const int32_t small_line_heights[] = {16, 20, 24, 28, 28, 32, 36, 40};

static const struct {
    float scale;
    const char *image;
} scales[] = {{1.0f, "sizes_100"}, {1.25f, "sizes_125"}, {1.5f, "sizes_150"}, {2.0f, "sizes_200"}};

static int32_t to_pixels(int32_t length, float scale)
{
    return (int32_t)((float)length * scale + 0.5f);
}

static void check_small_sizes(float scale, const char *image)
{
    start_text_app(260, 230, scale);
    int32_t y = 0;
    int32_t old_width = 0;
    for (size_t i = 0; i < sizeof(small_sizes) / sizeof(small_sizes[0]); i++) {
        const int32_t size = to_pixels(small_sizes[i], scale);
        const lv_font_t *font = get_font("Inter", 400, size);
        (void)add_label("Hamburg 0179", font, to_pixels(4, scale), y);
        y += to_pixels(small_line_heights[i], scale);

        /* The widths of the 12 glyphs in the font file have the sum 14088 / 2048 em. LVGL rounds each width. */
        const int32_t width = measure("Hamburg 0179", font);
        emp_check(LV_ABS(width - size * 14088 / 2048) <= 6, "the text has the width that the font file gives");
        emp_check(width > old_width, "a larger size makes the text wider");
        old_width = width;
    }
    emp_check_image(image);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

static void check_large_sizes(void)
{
    static const int32_t sizes[] = {48, 60, 72, 96, 128}; /* 5xl to 9xl */
    start_text_app(270, 160, 1.0f);
    int32_t x = 0;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        const lv_font_t *font = get_font("Inter", 400, sizes[i]);
        (void)add_label("g", font, x, 0);
        x += measure("g", font) + 4;
    }
    emp_check_image("sizes_large");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    for (size_t i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
        check_small_sizes(scales[i].scale, scales[i].image);
    }
    check_large_sizes();
    return emp_check_exit_code();
}
