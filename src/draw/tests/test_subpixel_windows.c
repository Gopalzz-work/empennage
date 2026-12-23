/* Each window uses the pixel order of its own monitor, and the order can change while the app runs. */

#include <emp_internal/input.h>
#include <emp_internal/platform.h>
#include <emp_internal/text.h>
#include <empennage/renderer.h>
#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>

#include <stdlib.h>
#include <string.h>

enum {
    WIDTH = 160,
    HEIGHT = 40,
    PIXELS = WIDTH * HEIGHT,
    BYTES = PIXELS * 4
};

typedef struct frame {
    uint8_t bytes[BYTES]; /* red, green, blue and alpha of each pixel */
} frame_t;

static bool can_have_colors; /* false: the software renderer, which has only grayscale text */

/* Opens a white window with black text. */
static emp_window_t *open_window(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = WIDTH, .height = HEIGHT}, &window) == EMP_OK,
              "a window opens");
    lv_obj_t *screen = emp_window_screen(window);
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    const lv_font_t *font = NULL;
    emp_check(emp_text_font("Inter", 400, 16, &font) == EMP_OK, "the font exists");
    lv_obj_t *label = lv_label_create(screen);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_black(), 0);
    lv_label_set_text(label, "Window HIll 4KX");
    lv_obj_center(label);
    return window;
}

/* The monitor of the window changes its order. The SDL3 code sends the same event. */
static void set_order(emp_window_t *window, emp_subpixel_t order)
{
    const emp_input_t input = {.kind = EMP_INPUT_PIXEL_ORDER, .pixel_order = order};
    emp_check(emp_window_input(window, &input) == EMP_OK, "the window accepts the order");
}

/* The app draws only what LVGL marked as changed, thus the event must mark the text. */
static void read_frame(const emp_window_t *window, frame_t *frame)
{
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    emp_check(emp_test_run(0) == EMP_OK &&
                  emp_platform_renderer()->read_frame(display, frame->bytes, sizeof(frame->bytes)) == EMP_OK,
              "the test reads the window");
}

/* Returns true if the red and blue parts of all pixels are exchanged. */
static bool is_mirrored(const frame_t *a, const frame_t *b)
{
    bool result = true;
    for (size_t i = 0; i < BYTES; i += 4U) {
        result = result && a->bytes[i] == b->bytes[i + 2U] && a->bytes[i + 1U] == b->bytes[i + 1U] &&
                 a->bytes[i + 2U] == b->bytes[i];
    }
    return result;
}

/* Black text on white is grayscale if the three parts of each pixel are equal. */
static bool is_grayscale(const frame_t *frame)
{
    bool result = true;
    for (size_t i = 0; i < BYTES; i += 4U) {
        result = result && frame->bytes[i] == frame->bytes[i + 1U] && frame->bytes[i] == frame->bytes[i + 2U];
    }
    return result;
}

static bool is_equal(const frame_t *a, const frame_t *b)
{
    return memcmp(a->bytes, b->bytes, BYTES) == 0;
}

/* Two monitors with different orders. Then the user exchanges the monitors of the windows. */
static void check_two_orders(emp_window_t *first, emp_window_t *second, const frame_t *grayscale)
{
    static frame_t rgb;
    static frame_t bgr;
    static frame_t frame;
    set_order(first, EMP_SUBPIXEL_RGB);
    read_frame(second, &frame);
    emp_check(is_equal(&frame, grayscale), "a new order does not change the other window");
    set_order(second, EMP_SUBPIXEL_BGR);
    read_frame(first, &rgb);
    read_frame(second, &bgr);
    emp_check(is_grayscale(&rgb) != can_have_colors, "only the Vulkan renderer has subpixel text");
    emp_check(is_mirrored(&rgb, &bgr), "the second window has the opposite order of colors");
    emp_check(is_equal(&rgb, &bgr) != can_have_colors, "the two images are different");

    set_order(first, EMP_SUBPIXEL_BGR);
    set_order(second, EMP_SUBPIXEL_RGB);
    read_frame(first, &frame);
    emp_check(is_equal(&frame, &bgr), "the first window has the order of its new monitor");
    read_frame(second, &frame);
    emp_check(is_equal(&frame, &rgb), "the second window has the order of its new monitor");

    set_order(first, EMP_SUBPIXEL_OFF);
    read_frame(first, &frame);
    emp_check(is_equal(&frame, grayscale), "without an order, the text is grayscale again");
    set_order(first, EMP_SUBPIXEL_RGB);
    read_frame(first, &frame);
    emp_check(is_equal(&frame, &rgb), "the first window has subpixel text again");
}

/* The renderer makes its subpixel images again, and each window keeps the order of its monitor. */
static void check_reset(emp_window_t *first, emp_window_t *second)
{
    static frame_t old_frames[2];
    static frame_t frame;
    set_order(second, EMP_SUBPIXEL_BGR);
    read_frame(first, &old_frames[0]);
    read_frame(second, &old_frames[1]);
    emp_check(!is_equal(&old_frames[0], &old_frames[1]), "the windows have different orders");
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(30) == EMP_OK, "the app runs after a driver reset");
    read_frame(first, &frame);
    emp_check(is_equal(&frame, &old_frames[0]), "a reset does not change the first window");
    read_frame(second, &frame);
    emp_check(is_equal(&frame, &old_frames[1]), "a reset does not change the second window");
}

static int largest_difference(const frame_t *a, const frame_t *b)
{
    int result = 0;
    for (size_t i = 0; i < BYTES; i++) {
        const int difference = abs((int)a->bytes[i] - (int)b->bytes[i]);
        result = LV_MAX(result, difference);
    }
    return result;
}

/* A small change draws only a part of the text again, and the other pixels stay. A subpixel image is one pixel wider at each
 * side than the letter that LVGL knows. LVGL does not draw a label if the change is outside of its box. The very light edge
 * of its first and last letter is then missing, thus the test accepts a small difference. */
static void check_small_changes(emp_window_t *window)
{
    static frame_t full;
    static frame_t frame;
    lv_obj_t *screen = emp_window_screen(window);
    lv_label_set_text(lv_obj_get_child(screen, 0), "AVjJTYfA jjVV");
    read_frame(window, &full);
    int difference = 0;
    for (int32_t x = 0; x < WIDTH; x++) {
        (void)lv_obj_invalidate_area(screen, &(lv_area_t){.x1 = x, .y1 = 0, .x2 = x, .y2 = HEIGHT - 1});
        read_frame(window, &frame);
        difference = LV_MAX(difference, largest_difference(&frame, &full));
    }
    emp_check(difference <= 4, "a new column of pixels looks as the old one");
}

/* Compares only the colors, because a window does not show the alpha. */
static bool has_equal_colors(const frame_t *a, const frame_t *b)
{
    bool result = true;
    for (size_t i = 0; i < BYTES; i += 4U) {
        result = result && memcmp(&a->bytes[i], &b->bytes[i], 3) == 0;
    }
    return result;
}

/* If a program uses the alpha of the image, no color can be larger than it. */
static bool has_correct_alpha(const frame_t *frame)
{
    bool result = true;
    for (size_t i = 0; i < BYTES; i += 4U) {
        const uint8_t *pixel = &frame->bytes[i];
        result = result && LV_MAX3(pixel[0], pixel[1], pixel[2]) <= pixel[3];
    }
    return result;
}

/* LVGL has a white layer below the screen. If an app also makes this layer transparent, the image of the display has pixels
 * with an alpha below 255. The window then shows the text as on a black screen. */
static void check_transparent_screen(emp_window_t *window)
{
    static frame_t white;
    static frame_t black;
    static frame_t frame;
    lv_obj_t *screen = emp_window_screen(window);
    lv_obj_t *label = lv_obj_get_child(screen, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0xF97316), 0);
    lv_obj_set_style_text_opa(label, LV_OPA_70, 0);
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    read_frame(window, &white);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    read_frame(window, &black);

    lv_obj_set_style_bg_opa(screen, LV_OPA_TRANSP, 0);
    read_frame(window, &frame);
    emp_check(is_equal(&frame, &white), "a transparent screen shows the white layer of LVGL");

    lv_obj_set_style_bg_opa(lv_display_get_layer_bottom(lv_obj_get_display(screen)), LV_OPA_TRANSP, 0);
    /* A new size gives the window a new image without content. */
    emp_check(emp_window_set_size(window, WIDTH, HEIGHT + 2) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  emp_window_set_size(window, WIDTH, HEIGHT) == EMP_OK,
              "the window gets a new image");
    read_frame(window, &frame);
    emp_check(has_equal_colors(&frame, &black), "without a background, the text looks as on a black screen");
    emp_check(has_correct_alpha(&frame), "no color is larger than the alpha");
}

/* The full window is drawn again in each frame, because the background color changes. */
static void check_steady_frames(emp_window_t *window)
{
    const uint64_t images = emp_text_image_count();
    const uint64_t allocations = emp_test_own_allocation_count();
    for (uint32_t i = 0; i < 20U; i++) {
        lv_obj_set_style_bg_color(emp_window_screen(window), lv_color_hex(0xFFFFFFU - i), 0);
        emp_check(emp_test_run(10) == EMP_OK, "a steady frame");
    }
    emp_check(emp_text_image_count() == images, "steady frames make no glyph image");
    emp_check(emp_test_own_allocation_count() == allocations, "Empennage allocates nothing in steady frames");
}

int main(void)
{
    static frame_t grayscale;
    static frame_t frame;
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_renderer_info_t info;
    emp_check(emp_renderer_info(&info) == EMP_OK, "the renderer reports its features");
    can_have_colors = info.renderer == EMP_RENDERER_VULKAN;
    if (can_have_colors && !info.dual_source_blending) {
        emp_check(emp_test_stop() == EMP_OK, "the test app stops");
        emp_check_skip("The GPU has no dual-source blending.");
        return emp_check_exit_code();
    }

    emp_window_t *first = open_window();
    emp_window_t *second = open_window();
    read_frame(first, &grayscale);
    read_frame(second, &frame);
    emp_check(is_grayscale(&grayscale) && is_equal(&grayscale, &frame), "at the start, the order is not known");
    check_two_orders(first, second, &grayscale);
    if (can_have_colors) {
        check_reset(first, second);
    }
    check_steady_frames(first);
    check_small_changes(first);
    check_transparent_screen(first);

    const emp_input_t wrong = {.kind = EMP_INPUT_PIXEL_ORDER, .pixel_order = EMP_SUBPIXEL_AUTO};
    emp_check(emp_window_input(first, &wrong) == EMP_ERROR_INVALID_ARGUMENT, "a monitor has no automatic order");
    emp_check(emp_window_close(second) == EMP_OK && emp_test_run(10) == EMP_OK, "a window closes");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
