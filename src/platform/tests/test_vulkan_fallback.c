/* Vulkan starts, but it cannot show images in the first window. With EMP_RENDERER_AUTO, the software renderer replaces it, and
 * the app sees no error. */

#include "real_window.h"
#include "vulkan_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

static const VkPhysicalDeviceType gpu_type = VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU; /* CI has only a CPU driver. */

static emp_renderer_t active_renderer(void)
{
    emp_renderer_info_t info = {0};
    emp_check(emp_renderer_info(&info) == EMP_OK, "the app can ask for the renderer");
    return info.renderer;
}

static vulkan_spy_t *start(emp_renderer_t renderer)
{
    vulkan_spy_t *spy = emp_test_load_vulkan_spy();
    if (spy == NULL) {
        return NULL;
    }
    spy->device_type = &gpu_type;
    emp_check(emp_start(&(emp_config_t){.renderer = renderer, .vulkan_validation = true}) == EMP_OK, "the app starts");
    emp_check(active_renderer() == EMP_RENDERER_VULKAN, "the app starts with Vulkan");
    return spy;
}

/* The next window cannot show Vulkan images. */
static void check_software_window(const vulkan_spy_t *spy)
{
    const unsigned int warnings = emp_test_log_count(EMP_LOG_WARNING);
    const unsigned int errors = emp_test_log_count(EMP_LOG_ERROR);
    test_window_t window;
    emp_test_open_window(&window, "Empennage software", EMP_PRESENT_VSYNC);
    if (window.window == NULL) {
        return;
    }
    emp_check(active_renderer() == EMP_RENDERER_SOFTWARE, "the software renderer replaces Vulkan");
    emp_check(emp_test_log_count(EMP_LOG_WARNING) == warnings + 1U, "the log contains one warning");
    emp_check(emp_test_log_count(EMP_LOG_ERROR) == errors, "the app continues, thus the log contains no new error");
    emp_check(spy->open_instances == 0U && spy->open_devices == 0U, "Vulkan does not run now");
    emp_check((SDL_GetWindowFlags(window.system_window) & SDL_WINDOW_VULKAN) == 0U,
              "the window of the system does not use Vulkan");
    emp_check(lv_color_brightness(lv_obj_get_style_text_color(emp_window_screen(window.window), LV_PART_MAIN)) > 200U,
              "the dark theme of the app stays active, thus the text is light");
    emp_check(emp_test_shows(&window), "the window shows the widgets");
    emp_test_set_color(&window, 1, 0xA855F7);
    emp_check(emp_test_shows(&window), "the window shows a change");

    test_window_t second;
    emp_test_open_window(&second, "Empennage second software", EMP_PRESENT_VSYNC);
    emp_check(second.window != NULL && emp_test_shows(&second), "a second window opens");
}

static void check_first_window(void)
{
    vulkan_spy_t *spy = start(EMP_RENDERER_AUTO);
    if (spy != NULL) {
        emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK, "the app selects a theme before its first window");
        spy->no_copy = true;
        check_software_window(spy);
        emp_test_stop_vulkan_app();
    }
}

static void check_later_window(void)
{
    vulkan_spy_t *spy = start(EMP_RENDERER_AUTO);
    if (spy == NULL) {
        return;
    }
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK, "the app selects a theme");
    test_window_t window;
    emp_test_open_window(&window, "Empennage Vulkan", EMP_PRESENT_VSYNC);
    emp_check(window.window != NULL && emp_test_shows(&window), "the first window shows Vulkan images");

    spy->only_srgb = true;
    emp_window_t *second = NULL;
    emp_check(emp_window_open(NULL, &second) == EMP_ERROR_NOT_SUPPORTED && second == NULL,
              "the renderer stays while a window is open");
    emp_check(active_renderer() == EMP_RENDERER_VULKAN && emp_test_shows(&window), "the open window continues");

    emp_check(emp_window_close(window.window) == EMP_OK, "the window closes");
    check_software_window(spy);
    emp_test_stop_vulkan_app();
}

/* The GPU has all functions, but one of them fails. */
static void check_failed_surface(void)
{
    vulkan_spy_t *spy = start(EMP_RENDERER_AUTO);
    if (spy != NULL) {
        emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK, "the app selects a theme");
        spy->failing_function = "vkGetPhysicalDeviceSurfaceSupportKHR";
        spy->failure = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DEVICE_MEMORY, UINT32_MAX};
        emp_window_t *window = NULL;
        emp_check(emp_window_open(NULL, &window) == EMP_ERROR_OUT_OF_MEMORY && active_renderer() == EMP_RENDERER_VULKAN,
                  "a different renderer does not help if the memory is full");
        emp_check(emp_test_log_count(EMP_LOG_ERROR) == 1U, "the log contains the error");
        spy->failure.result = VK_ERROR_SURFACE_LOST_KHR;
        check_software_window(spy);
        emp_test_stop_vulkan_app();
    }
}

static void check_selected_vulkan(void)
{
    vulkan_spy_t *spy = start(EMP_RENDERER_VULKAN);
    if (spy != NULL) {
        spy->no_copy = true;
        emp_window_t *window = NULL;
        emp_check(emp_window_open(NULL, &window) == EMP_ERROR_NOT_SUPPORTED && window == NULL,
                  "an app that selects Vulkan gets the error");
        emp_check(active_renderer() == EMP_RENDERER_VULKAN, "the renderer stays");
        emp_check(emp_test_log_count(EMP_LOG_ERROR) > 0U, "the log contains the reason as an error");
        emp_test_stop_vulkan_app();
    }
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    check_first_window();
    check_later_window();
    check_failed_surface();
    check_selected_vulkan();
    return emp_check_exit_code();
}
