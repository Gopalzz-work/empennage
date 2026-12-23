/* The configuration selects the renderer, and a failed start leaves nothing behind. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <string.h>

typedef struct counts {
    unsigned int warnings;
    unsigned int errors;
} counts_t;

static void count_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)message;
    counts_t *counts = user_data;
    counts->warnings += level == EMP_LOG_WARNING ? 1U : 0U;
    counts->errors += level == EMP_LOG_ERROR ? 1U : 0U;
}

static void check_software(counts_t *counts)
{
    *counts = (counts_t){0};
    emp_renderer_info_t info;
    emp_check(emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE}) == EMP_OK, "the software renderer starts");
    emp_check(emp_renderer_info(&info) == EMP_OK && info.renderer == EMP_RENDERER_SOFTWARE,
              "the app can ask for the renderer");
    emp_check(counts->warnings == 0U && counts->errors == 0U, "the selected software renderer causes no message");
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
}

/* The result depends on the computer, but each result has a rule. */
static void check_automatic(counts_t *counts)
{
    *counts = (counts_t){0};
    emp_renderer_info_t info;
    emp_check(emp_start(NULL) == EMP_OK, "the default configuration always starts");
    emp_check(emp_renderer_info(&info) == EMP_OK, "the app can ask for the renderer");
    emp_check((info.renderer == EMP_RENDERER_SOFTWARE) == (counts->warnings == 1U),
              "the log contains a warning if the software renderer replaces Vulkan");
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
}

/* CTest selects the dummy video driver of SDL3. Its windows cannot show Vulkan images, also on a computer with a GPU. */
static void check_vulkan(counts_t *counts)
{
    *counts = (counts_t){0};
    emp_check(emp_start(&(emp_config_t){.renderer = EMP_RENDERER_VULKAN}) == EMP_ERROR_NO_VULKAN,
              "Vulkan does not start if the windows cannot show its images");
    emp_check(counts->errors > 0U, "the log contains the reason of a failed start");
    emp_check(!lv_is_initialized(), "LVGL does not run after a failed start");
    emp_check(emp_stop() == EMP_ERROR_NOT_STARTED, "Empennage does not run after a failed start");
}

int main(void)
{
    counts_t counts;
    emp_log_set(count_message, &counts);
    emp_renderer_info_t info;
    emp_check(emp_renderer_info(&info) == EMP_ERROR_NOT_STARTED, "there is no renderer before the start");
    check_vulkan(&counts);
    check_software(&counts);
    check_automatic(&counts);
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
