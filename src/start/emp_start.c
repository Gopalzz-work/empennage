/* emp_start and emp_stop. This is the only place that knows all modules and their order. */

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <emp_internal/style.h>
#include <emp_internal/text.h>
#include <emp_internal/theme.h>
#include <emp_internal/vulkan_driver.h>
#include <emp_internal/widget_use.h>

#include <stdbool.h>
#include <stddef.h>

/* The CMake options EMP_RENDERER_VULKAN and EMP_RENDERER_SOFTWARE select the renderers of the build. NULL: the build does not
 * have the renderer. */
#if EMP_HAS_VULKAN
static const emp_render_driver_t *const vulkan_driver = &emp_vulkan_driver;
#else
static const emp_render_driver_t *const vulkan_driver = NULL;
#endif
#if EMP_HAS_SOFTWARE
static const emp_render_driver_t *const software_driver = &emp_software_driver;
#else
static const emp_render_driver_t *const software_driver = NULL;
#endif

static const emp_render_driver_t *render_driver;
static bool stops; /* emp_stop stops the modules now. */

static emp_result_t start_driver(const emp_render_driver_t *driver, const emp_config_t *config)
{
    const emp_result_t result = driver->start(config);
    if (result == EMP_OK) {
        render_driver = driver;
        emp_platform_set_renderer(driver);
    }
    return result;
}

static void stop_renderer(void)
{
    emp_platform_set_renderer(NULL);
    if (render_driver != NULL) {
        render_driver->stop();
    }
    render_driver = NULL;
}

/* Vulkan runs, but it cannot show images in the first window. */
static emp_result_t replace_vulkan(emp_result_t reason)
{
    emp_log(EMP_LOG_WARNING, "Vulkan cannot show images in a window: %s. The slower software renderer draws the UI.",
            emp_result_text(reason));
    stop_renderer();
    return start_driver(software_driver, &(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE});
}

/* With a fallback, the reasons of a failure are not errors, because the software renderer replaces Vulkan. */
static emp_result_t start_vulkan(const emp_config_t *config, bool has_fallback)
{
    emp_log_set_fallback(has_fallback);
    const emp_result_t result = start_driver(vulkan_driver, config);
    emp_log_set_fallback(false);
    if (result == EMP_OK && has_fallback) {
        emp_platform_set_renderer_fallback(replace_vulkan);
    }
    return result;
}

static emp_result_t refuse_renderer(const char *name, const char *option)
{
    emp_log(EMP_LOG_ERROR, "This build does not have the %s renderer, because the CMake option %s is off.", name, option);
    return EMP_ERROR_NOT_SUPPORTED;
}

static emp_result_t start_renderer(const emp_config_t *config)
{
    if (config->renderer == EMP_RENDERER_VULKAN && vulkan_driver == NULL) {
        return refuse_renderer("Vulkan", "EMP_RENDERER_VULKAN");
    }
    if (config->renderer == EMP_RENDERER_SOFTWARE && software_driver == NULL) {
        return refuse_renderer("software", "EMP_RENDERER_SOFTWARE");
    }
    if (config->renderer != EMP_RENDERER_SOFTWARE && vulkan_driver != NULL) {
        const bool has_fallback = config->renderer == EMP_RENDERER_AUTO && software_driver != NULL;
        const emp_result_t result = start_vulkan(config, has_fallback);
        if (result == EMP_OK || !has_fallback) {
            return result;
        }
        emp_log(EMP_LOG_WARNING, "Vulkan did not start: %s. The slower software renderer draws the UI.",
                emp_result_text(result));
    }
    return start_driver(software_driver, config);
}

static emp_result_t start_style(const emp_config_t *config)
{
    static const emp_widget_facts_t facts = {emp_widget_runs_callback, emp_widget_is_deleting,
                                             emp_callback_is_removed, emp_callback_gets};
    emp_style_set_widget_facts(&facts);
    return emp_style_start(config);
}

static emp_result_t start_theme(const emp_config_t *config)
{
    const emp_result_t result = emp_theme_start(config);
    if (result == EMP_OK) {
        emp_platform_set_display_setup(emp_theme_setup_display);
    }
    return result;
}

static void stop_theme(void)
{
    emp_platform_set_display_setup(NULL);
    emp_theme_stop();
}

typedef struct module {
    const char *name;
    emp_result_t (*start)(const emp_config_t *config);
    void (*stop)(void);
} module_t;

/* A module comes after the modules that it uses. The stop order is the opposite. */
static const module_t modules[] = {
    {"core", emp_core_start, emp_core_stop},
    {"platform", emp_platform_start, emp_platform_stop},
    {"text", emp_text_start, emp_text_stop},
    {"renderer", start_renderer, stop_renderer},
    {"style", start_style, emp_style_stop},
    {"theme", start_theme, stop_theme},
};

enum { MODULE_COUNT = sizeof(modules) / sizeof(modules[0]) };

/* Stops the first count modules. */
static void stop_modules(size_t count)
{
    for (size_t i = count; i > 0U; i--) {
        modules[i - 1U].stop();
    }
}

emp_result_t emp_start(const emp_config_t *config)
{
    static const emp_config_t default_config = {0};
    const emp_config_t *used_config = config != NULL ? config : &default_config;
    for (size_t i = 0; i < MODULE_COUNT; i++) {
        const emp_result_t result = modules[i].start(used_config);
        if (result != EMP_OK) {
            emp_log(EMP_LOG_ERROR, "The %s module did not start: %s.", modules[i].name, emp_result_text(result));
            stop_modules(i);
            return result;
        }
    }
    emp_core_accept_calls(true);
    emp_platform_accept_messages();
    return EMP_OK;
}

static void stop_app(void)
{
    stops = true;
    emp_platform_close_windows();
    emp_core_accept_calls(false);
    stop_modules(MODULE_COUNT);
    stops = false;
}

emp_result_t emp_stop(void)
{
    const emp_result_t result = emp_check_ui_call();
    /* While the app stops, message handlers and the callbacks of deleted widgets run. They can also call emp_stop. */
    if (result == EMP_OK && !stops && !emp_platform_stop_later(stop_app)) {
        stop_app();
    }
    return result;
}
