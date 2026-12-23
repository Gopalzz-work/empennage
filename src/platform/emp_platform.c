#include <emp_internal/platform.h>

#include <stddef.h>

static const emp_render_driver_t *render_driver;

void emp_platform_set_windowless(bool windowless)
{
    (void)windowless;
}

emp_result_t emp_platform_start(const emp_config_t *config)
{
    (void)config;
    return EMP_OK;
}

void emp_platform_set_renderer(const emp_render_driver_t *driver)
{
    render_driver = driver;
}

const emp_render_driver_t *emp_platform_renderer(void)
{
    return render_driver;
}

void emp_platform_close_windows(void)
{
}

void emp_platform_stop(void)
{
    render_driver = NULL;
}

emp_result_t emp_platform_step(uint32_t max_wait_ms)
{
    (void)max_wait_ms;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_run(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_quit(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_renderer_info(emp_renderer_info_t *info)
{
    if (info == NULL) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (render_driver == NULL) {
        return EMP_ERROR_NOT_STARTED;
    }
    render_driver->get_info(info);
    return EMP_OK;
}
