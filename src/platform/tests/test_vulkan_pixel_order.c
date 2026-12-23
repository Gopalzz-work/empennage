/* The pixel order of the monitor changes while a window of the system shows Vulkan images, for example because the user moves
 * the window to a different monitor. The test reads the image from the window system. */

#include "real_window.h"
#include "system_user.h"
#include "vulkan_window.h"

#include <emp_internal/input.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

/* The part of the window that contains the text, in display pixels. No box of the test window is there. */
enum { TEXT_X = 120, TEXT_Y = 10, TEXT_WIDTH = 120, TEXT_HEIGHT = 30, TEXT_PIXELS = TEXT_WIDTH * TEXT_HEIGHT };

static system_pixel_t rgb_image[TEXT_PIXELS];
static system_pixel_t image[TEXT_PIXELS];

static void look(const test_window_t *window, system_pixel_t *pixels)
{
    for (int i = 0; i < TEXT_PIXELS; i++) {
        pixels[i] = (system_pixel_t){TEXT_X + i % TEXT_WIDTH, TEXT_Y + i / TEXT_WIDTH, 0U};
    }
    emp_check(system_user_sees(window->system_window, pixels, TEXT_PIXELS), "the user sees the window");
    /* On Windows, a look causes a full frame. It must be complete before the next change, because it could hide an error. */
    emp_test_run_window(100);
}

static void set_order(const test_window_t *window, emp_subpixel_t order)
{
    const emp_input_t input = {.kind = EMP_INPUT_PIXEL_ORDER, .pixel_order = order};
    emp_check(emp_window_input(window->window, &input) == EMP_OK, "the window accepts the order");
}

static uint32_t swap_red_and_blue(uint32_t color)
{
    return (color & 0xFFU) << 16U | (color & 0xFF00U) | (color >> 16U & 0xFFU);
}

/* The text is black on white. Thus the image for BGR is the image for RGB with red in place of blue. */
static bool is_expected(emp_subpixel_t order)
{
    for (int i = 0; i < TEXT_PIXELS; i++) {
        const uint32_t rgb = rgb_image[i].color;
        if (image[i].color != (order == EMP_SUBPIXEL_RGB ? rgb : swap_red_and_blue(rgb))) {
            return false;
        }
    }
    return true;
}

static int count_colored(const system_pixel_t *pixels)
{
    int count = 0;
    for (int i = 0; i < TEXT_PIXELS; i++) {
        count += pixels[i].color != swap_red_and_blue(pixels[i].color) ? 1 : 0;
    }
    return count;
}

static int count_dark(const system_pixel_t *pixels)
{
    int count = 0;
    for (int i = 0; i < TEXT_PIXELS; i++) {
        count += (pixels[i].color & 0xFF00U) < 0x4000U ? 1 : 0;
    }
    return count;
}

/* After the change of the order, the app changes only small boxes. Each image of the swapchain must have the new text. There
 * is only one look for each change of the order, because a look can cause a full frame. */
static void check_changes(test_window_t *window)
{
    enum { FRAMES = 8 };
    static const uint32_t colors[] = {0xA855F7, 0x3B82F6, 0xF97316, 0x14B8A6};
    bool correct = true;
    for (int frames = 1; frames <= FRAMES; frames++) {
        const emp_subpixel_t order = frames % 2 == 0 ? EMP_SUBPIXEL_RGB : EMP_SUBPIXEL_BGR;
        set_order(window, order);
        emp_test_run_window(60);
        for (int i = 0; i < frames; i++) {
            emp_test_set_color(window, i % TEST_BOX_COUNT, colors[(frames + i) % 4]);
            emp_test_run_window(40);
        }
        look(window, image);
        correct = is_expected(order) && correct;
    }
    emp_check(correct, "each image of the window has the text for the new order");
}

static void check_window(void)
{
    test_window_t window;
    emp_test_open_window(&window, "Empennage pixel order", EMP_PRESENT_VSYNC);
    lv_obj_t *screen = emp_window_screen(window.window);
    if (screen == NULL) {
        return;
    }
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    lv_obj_t *label = emp_label_create(screen, &(emp_label_desc_t){.text = "|llIiH|"});
    lv_obj_set_style_text_color(label, lv_color_black(), 0);
    lv_obj_set_pos(label, TEXT_X + 4, TEXT_Y + 4);
    emp_test_run_window(300);

    set_order(&window, EMP_SUBPIXEL_RGB);
    emp_test_run_window(300);
    look(&window, rgb_image);
    emp_check(count_dark(rgb_image) > 0 && count_colored(rgb_image) > 0, "the window shows subpixel text");
    check_changes(&window);

    set_order(&window, EMP_SUBPIXEL_OFF);
    emp_test_run_window(300);
    look(&window, image);
    emp_check(count_dark(image) > 0 && count_colored(image) == 0, "the window shows grayscale text");
}

int main(void)
{
    if (!emp_test_has_monitor() || emp_test_start_vulkan_app() == NULL) {
        return emp_check_exit_code();
    }
    emp_renderer_info_t info;
    emp_check(emp_renderer_info(&info) == EMP_OK, "the renderer reports its features");
    if (info.dual_source_blending) {
        check_window();
    } else {
        emp_check_skip("The GPU has no dual-source blending.");
    }
    emp_test_stop_vulkan_app();
    return emp_check_exit_code();
}
