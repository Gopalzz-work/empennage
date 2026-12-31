/* A test needs no change for a second renderer. This test connects a different driver, which draws with a different color
 * order. The testkit uses its image and its own folder of golden images. */

#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>

static const emp_render_driver_t *first_driver; /* the software renderer */
static unsigned int read_count;
static unsigned int reset_count;

/* Exchanges red and blue, thus the image is different from that of the software renderer. */
static emp_result_t read_frame(lv_display_t *display, uint8_t *pixels, size_t size)
{
    read_count++;
    const emp_result_t result = first_driver->read_frame(display, pixels, size);
    for (size_t i = 0; result == EMP_OK && i < size; i += 4U) {
        const uint8_t red = pixels[i];
        pixels[i] = pixels[i + 2U];
        pixels[i + 2U] = red;
    }
    return result;
}

static emp_result_t simulate_reset(void)
{
    reset_count++;
    return EMP_OK;
}

static void get_info(emp_renderer_info_t *info)
{
    *info = (emp_renderer_info_t){.renderer = EMP_RENDERER_VULKAN};
}

int main(void)
{
    const emp_test_desc_t desc = {.config.renderer = EMP_RENDERER_SOFTWARE, .width = 64, .height = 48};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    emp_check(emp_test_reset_gpu() == EMP_ERROR_NOT_SUPPORTED, "the software renderer has no GPU");

    first_driver = emp_platform_renderer();
    emp_render_driver_t driver = *first_driver;
    driver.read_frame = read_frame;
    driver.simulate_reset = simulate_reset;
    driver.get_info = get_info;
    emp_platform_set_renderer(&driver);

    lv_obj_t *screen = emp_test_screen();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0xFF8000), 0);
    emp_check_image("second_renderer");
    emp_check(read_count == 1U, "the image comes from the second renderer");
    emp_check(emp_test_reset_gpu() == EMP_OK && reset_count == 1U, "the reset goes to the second renderer");

    emp_platform_set_renderer(first_driver);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
