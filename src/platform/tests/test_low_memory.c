/* The software renderer has no memory for the new size of a window. The app gets an error, and the window keeps its last size
 * until it gets a size that fits. */

#include <emp_internal/memory.h>
#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

enum { WIDTH = 64, HEIGHT = 48, IMAGE_MAX = 1000 * 1000 /* bytes */ };

static bool is_large(size_t size)
{
    return size > IMAGE_MAX;
}

static bool shows_color(uint32_t width, uint32_t height, uint32_t color)
{
    static uint8_t pixels[WIDTH * HEIGHT * 4];
    const size_t size = (size_t)width * height * 4U;
    lv_display_t *display = lv_obj_get_display(emp_test_screen());
    if (size > sizeof(pixels) || emp_platform_renderer()->read_frame(display, pixels, size) != EMP_OK) {
        return false;
    }
    for (size_t i = 0; i < size; i += 4U) {
        const uint32_t seen = (uint32_t)pixels[i] << 16U | (uint32_t)pixels[i + 1U] << 8U | pixels[i + 2U];
        if (seen != color) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const emp_test_desc_t desc = {.config.renderer = EMP_RENDERER_SOFTWARE, .width = WIDTH, .height = HEIGHT};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    lv_obj_set_style_bg_color(emp_test_screen(), lv_color_hex(0x336699), 0);
    emp_check(emp_test_run(20) == EMP_OK && shows_color(WIDTH, HEIGHT, 0x336699), "the window shows its color");

    emp_memory_simulate_failure(is_large);
    emp_check(emp_test_resize(1000, 800) == EMP_OK, "the window gets a large size");
    emp_check(emp_test_run(0) == EMP_ERROR_OUT_OF_MEMORY, "the event loop returns the error");
    lv_obj_set_style_bg_color(emp_test_screen(), lv_color_hex(0x669933), 0);
    emp_check(emp_test_run(100) == EMP_OK, "it returns the error one time");
    emp_check(shows_color(WIDTH, HEIGHT, 0x669933), "the window works with its last size");
    emp_memory_simulate_failure(NULL);

    emp_check(emp_test_resize(WIDTH, HEIGHT - 8) == EMP_OK, "the window gets a size that fits");
    lv_obj_set_style_bg_color(emp_test_screen(), lv_color_hex(0x993366), 0);
    emp_check(emp_test_run(20) == EMP_OK && shows_color(WIDTH, HEIGHT - 8, 0x993366), "the window works again");

    emp_memory_simulate_failure(is_large);
    emp_check(emp_test_resize(1000, 800) == EMP_OK, "the memory is full again");
    emp_memory_simulate_failure(NULL);
    emp_check(emp_test_stop() == EMP_OK, "the app stops before the next frame");
    return emp_check_exit_code();
}
