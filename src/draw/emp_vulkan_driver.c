#include <emp_internal/vulkan_driver.h>

static emp_result_t start(const emp_config_t *config)
{
    (void)config;
    return EMP_ERROR_NOT_SUPPORTED;
}

static void stop(void)
{
}

static emp_result_t add_display(lv_display_t *display, emp_window_t *window)
{
    (void)display;
    (void)window;
    return EMP_ERROR_NOT_SUPPORTED;
}

static void remove_display(lv_display_t *display)
{
    (void)display;
}

static emp_result_t read_frame(lv_display_t *display, uint8_t *pixels, size_t size)
{
    (void)display;
    (void)pixels;
    (void)size;
    return EMP_ERROR_NOT_SUPPORTED;
}

static emp_result_t simulate_reset(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

static void get_info(emp_renderer_info_t *info)
{
    *info = (emp_renderer_info_t){.renderer = EMP_RENDERER_VULKAN};
}

const emp_render_driver_t emp_vulkan_driver = {
    .start = start,
    .stop = stop,
    .add_display = add_display,
    .remove_display = remove_display,
    .read_frame = read_frame,
    .simulate_reset = simulate_reset,
    .get_info = get_info,
};
