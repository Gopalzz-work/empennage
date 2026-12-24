/* The glyph images for the draw module. */

#include "text_test.h"

#include <emp_internal/text.h>

#include <stdlib.h>
#include <string.h>

enum { IMAGE_SIZE_MAX = 64 * 64 * 3 };

static uint32_t get_glyph_number(const lv_font_t *font, uint32_t letter)
{
    lv_font_glyph_dsc_t glyph;
    emp_check(lv_font_get_glyph_dsc(font, &glyph, letter, 0) && glyph.resolved_font == font, "the font has the letter");
    return glyph.gid.index;
}

/* The letter A of blocks-regular.ttf is a box from (100, 0) to (700, 700) in an em of 1000. */
static void check_box(void)
{
    const lv_font_t *font = get_font("Blocks", 400, 20);
    emp_glyph_image_t image = {0};
    const uint32_t glyph = get_glyph_number(font, 'A');
    emp_check(emp_text_glyph_image(font, glyph, EMP_GLYPH_GRAYSCALE, &image) == EMP_OK, "a grayscale image");
    emp_check(image.left == 2 && image.top == 14 && image.width == 12U && image.height == 14U && image.stride >= 12U,
              "the box has its size and position");
    for (size_t row = 0; row < image.height; row++) {
        for (size_t x = 0; x < image.width; x++) {
            emp_check(image.pixels[row * image.stride + x] == 255U, "the box covers all pixels");
        }
    }
    emp_check(emp_text_glyph_image(font, get_glyph_number(font, ' '), EMP_GLYPH_GRAYSCALE, &image) == EMP_OK &&
                  image.width == 0U && image.height == 0U, "a space has no pixels");
}

/* At 25 pixels, the box starts at 2.5. Thus the pixel 2 has its right half in the box: red 0, blue 255. */
static void check_subpixel_order(void)
{
    const lv_font_t *font = get_font("Blocks", 400, 25);
    const uint32_t glyph = get_glyph_number(font, 'A');
    emp_glyph_image_t image = {0};
    emp_check(emp_text_glyph_image(font, glyph, EMP_GLYPH_SUBPIXEL_RGB, &image) == EMP_OK, "an RGB image");
    emp_check(image.stride >= (size_t)image.width * 3U && image.left <= 2 && image.height > 5U, "the size of the image");
    const uint8_t *pixel = image.pixels + 5U * image.stride + (size_t)(2 - image.left) * 3U;
    const uint8_t red = pixel[0];
    const uint8_t green = pixel[1];
    const uint8_t blue = pixel[2];
    emp_check(red < green && green < blue, "the left edge of a box covers more of the blue part");

    emp_check(emp_text_glyph_image(font, glyph, EMP_GLYPH_SUBPIXEL_BGR, &image) == EMP_OK, "a BGR image");
    pixel = image.pixels + 5U * image.stride + (size_t)(2 - image.left) * 3U;
    emp_check(pixel[0] == blue && pixel[1] == green && pixel[2] == red,
              "on a BGR monitor, the left edge covers more of the red part");
}

/* The three color parts together cover the same area as the grayscale image. */
static void check_coverage(const lv_font_t *font, uint32_t letter)
{
    const uint32_t glyph = get_glyph_number(font, letter);
    static const emp_glyph_format_t formats[] = {EMP_GLYPH_GRAYSCALE, EMP_GLYPH_SUBPIXEL_RGB, EMP_GLYPH_SUBPIXEL_BGR};
    int64_t sums[3] = {0};
    for (size_t i = 0; i < 3U; i++) {
        emp_glyph_image_t image = {0};
        emp_check(emp_text_glyph_image(font, glyph, formats[i], &image) == EMP_OK, "the image exists");
        const size_t bytes = i == 0U ? 1U : 3U;
        for (size_t row = 0; row < image.height; row++) {
            for (size_t x = 0; x < image.width * bytes; x++) {
                sums[i] += image.pixels[row * image.stride + x];
            }
        }
    }
    emp_check(llabs(sums[1] - 3 * sums[0]) * 50 < 3 * sums[0], "subpixel text is as dark as grayscale text");
    emp_check(sums[1] == sums[2], "both orders have the same coverage");
}

/* In each row, the three color parts must have the same sum. Otherwise the user sees a color at a black letter. Inter
 * draws these letters with shapes that overlap, which is a difficult case. */
static void check_color_balance(void)
{
    static const char letters[] = "4AKQXZfkltx{+";
    static const int32_t sizes[] = {12, 14, 16, 20, 24};
    int64_t largest = 0;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]) * (sizeof(letters) - 1U); i++) {
        const lv_font_t *font = get_font("Inter", 400, sizes[i / (sizeof(letters) - 1U)]);
        const uint32_t glyph = get_glyph_number(font, (uint8_t)letters[i % (sizeof(letters) - 1U)]);
        emp_glyph_image_t image = {0};
        emp_check(emp_text_glyph_image(font, glyph, EMP_GLYPH_SUBPIXEL_RGB, &image) == EMP_OK, "the image exists");
        for (size_t row = 0; row < image.height; row++) {
            int64_t sums[3] = {0};
            for (size_t x = 0; x < image.width * 3U; x++) {
                sums[x % 3U] += image.pixels[row * image.stride + x];
            }
            largest = LV_MAX3(largest, llabs(sums[0] - sums[1]), llabs(sums[2] - sums[1]));
        }
    }
    emp_check(largest <= 8, "a letter has no color: the difference in a row is 3 % of one pixel or less");
}

/* font, glyph and format are the key of the glyph texture. */
static void check_key(void)
{
    const lv_font_t *font = get_font("Inter", 500, 30);
    const uint32_t glyph = get_glyph_number(font, 'g');
    static uint8_t old_pixels[IMAGE_SIZE_MAX];
    emp_glyph_image_t old_image = {0};
    emp_check(emp_text_glyph_image(font, glyph, EMP_GLYPH_GRAYSCALE, &old_image) == EMP_OK, "the first image");
    const size_t size = old_image.stride * old_image.height;
    emp_check(size > 0U && size <= sizeof(old_pixels), "the image is small");
    (void)memcpy(old_pixels, old_image.pixels, size <= sizeof(old_pixels) ? size : 0U);

    emp_check(add_font_file("Symbols", "symbols.otf", true) == EMP_OK, "the app adds a font later");
    emp_glyph_image_t image = {0};
    emp_check(emp_text_glyph_image(font, glyph, EMP_GLYPH_GRAYSCALE, &image) == EMP_OK, "the second image");
    emp_check(image.width == old_image.width && image.height == old_image.height &&
                  memcmp(image.pixels, old_pixels, size) == 0, "the same key gives the same image");
    emp_check(get_glyph_number(font, 'g') == glyph, "the glyph number does not change");
}

static void check_wrong_arguments(void)
{
    emp_glyph_image_t image = {0};
    emp_check(emp_text_glyph_image(lv_font_get_default(), 1, EMP_GLYPH_GRAYSCALE, &image) == EMP_ERROR_INVALID_ARGUMENT,
              "a font of LVGL");
    const lv_font_t *font = get_font("Inter", 400, 16);
    emp_check(emp_text_glyph_image(font, 0xFFFF, EMP_GLYPH_GRAYSCALE, &image) == EMP_ERROR_INVALID_ARGUMENT,
              "a glyph that does not exist");
    emp_check(emp_text_glyph_image(font, 0x7F0001, EMP_GLYPH_GRAYSCALE, &image) == EMP_ERROR_INVALID_ARGUMENT,
              "a font file that does not exist");
}

int main(void)
{
    start_text_app(100, 100, 1.0f);
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", false) == EMP_OK, "the app adds a font");
    check_box();
    check_subpixel_order();
    check_coverage(get_font("Inter", 400, 16), 'g');
    check_coverage(get_font("Inter", 700, 40), 'W');
    check_color_balance();
    check_key();
    check_wrong_arguments();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
