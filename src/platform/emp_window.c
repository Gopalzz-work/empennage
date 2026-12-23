#include <emp_internal/vulkan_surface.h>
#include <empennage/window.h>

#include <stddef.h>

emp_result_t emp_window_open(const emp_window_desc_t *desc, emp_window_t **window)
{
    (void)desc;
    (void)window;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_window_close(emp_window_t *window)
{
    (void)window;
    return EMP_ERROR_NOT_SUPPORTED;
}

lv_obj_t *emp_window_screen(const emp_window_t *window)
{
    (void)window;
    return NULL;
}

emp_result_t emp_window_set_size(emp_window_t *window, int32_t width, int32_t height)
{
    (void)window;
    (void)width;
    (void)height;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_window_set_title(emp_window_t *window, const char *title)
{
    (void)window;
    (void)title;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_window_pixel_size(const emp_window_t *window, uint32_t *width, uint32_t *height)
{
    (void)window;
    *width = 0;
    *height = 0;
}

emp_present_mode_t emp_window_present_mode(const emp_window_t *window)
{
    (void)window;
    return EMP_PRESENT_VSYNC;
}

emp_subpixel_t emp_window_pixel_order(const emp_window_t *window)
{
    (void)window;
    return EMP_SUBPIXEL_OFF;
}
