/* Text in a steady frame makes no new glyph image. */

#include "text_test.h"

#include <emp_internal/text.h>

#include <stdio.h>

static void fill_window(void)
{
    static const uint32_t weights[] = {400, 600, 700};
    static const int32_t sizes[] = {12, 14, 16, 20, 24};
    int32_t y = 0;
    for (size_t i = 0; i < 15U; i++) {
        const int32_t size = sizes[i % 5U];
        (void)add_label("The quick brown fox jumps over the lazy dog 0123456789", get_font("Inter", weights[i / 5U], size),
                        0, y);
        y += size * 3 / 2;
    }
}

/* The full window is drawn again in each frame, because the background color changes. */
static void check_steady_frames(void)
{
    start_text_app(800, 400, 1.0f);
    fill_window();
    emp_check(emp_test_run(10) == EMP_OK, "the first frame");
    const uint64_t images = emp_text_image_count();
    emp_check(images > 15U * 20U, "the first frame makes the glyph images");
    const uint32_t frames = emp_test_frame_count();
    const uint64_t own_allocations = emp_test_own_allocation_count();
    for (uint32_t i = 0; i < 100U; i++) {
        lv_obj_set_style_bg_color(emp_test_screen(), lv_color_hex(0xFFFFFFU - i), 0);
        emp_check(emp_test_run(10) == EMP_OK, "a steady frame");
    }
    emp_check(emp_test_frame_count() >= frames + 10U, "the app draws steady frames");
    emp_check(emp_text_image_count() == images, "steady frames make no glyph image");
    emp_check(emp_test_own_allocation_count() == own_allocations, "Empennage allocates nothing in steady frames");

    emp_check(emp_test_run(100) == EMP_OK, "LVGL finishes its work");
    const uint64_t allocations = emp_test_allocation_count();
    emp_check(emp_test_run(1000) == EMP_OK, "idle frames");
    emp_check(emp_test_allocation_count() == allocations, "idle frames allocate nothing");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

/* Measures each printable ASCII character. It returns the number of new glyph images. */
static uint64_t use_characters(int32_t size)
{
    const lv_font_t *font = get_font("Inter", 400, size);
    const uint64_t images = emp_text_image_count();
    for (uint32_t letter = '!'; letter <= '~'; letter++) {
        (void)lv_font_get_glyph_width(font, letter, 0);
    }
    return emp_text_image_count() - images;
}

/* docs/fonts.md states the limits: 8192 images and 16 MB. */
static void check_cache_limits(void)
{
    enum { CHARACTERS = '~' - '!' + 1 };
    start_text_app(100, 100, 1.0f);
    for (int32_t size = 10; size < 10 + 87; size++) {
        emp_check(use_characters(size) == CHARACTERS, "a new size makes new images");
    }
    emp_check(use_characters(10) == 0U, "8178 images stay in the cache");
    emp_check(use_characters(97) == CHARACTERS, "the cache accepts more images");
    emp_check(use_characters(10) == 0U, "the cache keeps the images that the app used last");
    emp_check(use_characters(11) == CHARACTERS, "the cache removes the oldest images");

    (void)use_characters(1000); /* more than 16 MB */
    emp_check(use_characters(10) == CHARACTERS, "large images also remove the oldest images");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    check_steady_frames();
    check_cache_limits();
    return emp_check_exit_code();
}
