/* The configuration selects the renderer, and a failed start leaves nothing behind. The CMake options EMP_RENDERER_VULKAN and
 * EMP_RENDERER_SOFTWARE select the renderers that the build has. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <string.h>

typedef struct counts {
    unsigned int warnings;
    unsigned int errors;
    const char *option;        /* the build option that a message must name */
    unsigned int option_errors; /* the errors that name it */
} counts_t;

static void count_message(emp_log_level_t level, const char *message, void *user_data)
{
    counts_t *counts = user_data;
    counts->warnings += level == EMP_LOG_WARNING ? 1U : 0U;
    if (level == EMP_LOG_ERROR) {
        counts->errors++;
        counts->option_errors += counts->option != NULL && strstr(message, counts->option) != NULL ? 1U : 0U;
    }
}

static void check_nothing_runs(void)
{
    emp_check(!lv_is_initialized(), "LVGL does not run after a failed start");
    emp_check(emp_stop() == EMP_ERROR_NOT_STARTED, "Empennage does not run after a failed start");
}

/* The build does not have the renderer. */
static void check_missing(counts_t *counts, emp_renderer_t renderer, const char *option)
{
    *counts = (counts_t){.option = option};
    emp_check(emp_start(&(emp_config_t){.renderer = renderer}) == EMP_ERROR_NOT_SUPPORTED,
              "a renderer that is not in the build does not start");
    emp_check(counts->option_errors == 1U, "the log names the build option");
    check_nothing_runs();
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
    const bool replaces_vulkan = EMP_HAS_VULKAN && info.renderer == EMP_RENDERER_SOFTWARE;
    emp_check(replaces_vulkan == (counts->warnings == 1U),
              "the log contains a warning only if the software renderer replaces Vulkan");
    emp_check(counts->errors == 0U, "the default configuration causes no error");
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
}

/* CTest selects the dummy video driver of SDL3. Its windows cannot show Vulkan images, also on a computer with a GPU. */
static void check_vulkan(counts_t *counts, emp_renderer_t renderer)
{
    *counts = (counts_t){0};
    emp_check(emp_start(&(emp_config_t){.renderer = renderer}) == EMP_ERROR_NO_VULKAN,
              "Vulkan does not start if the windows cannot show its images");
    emp_check(counts->errors > 0U, "the log contains the reason of a failed start");
    emp_check(counts->warnings == 0U, "nothing replaces Vulkan");
    check_nothing_runs();
}

int main(void)
{
    counts_t counts;
    emp_log_set(count_message, &counts);
    emp_renderer_info_t info;
    emp_check(emp_renderer_info(&info) == EMP_ERROR_NOT_STARTED, "there is no renderer before the start");
    if (EMP_HAS_VULKAN) {
        check_vulkan(&counts, EMP_RENDERER_VULKAN);
    } else {
        check_missing(&counts, EMP_RENDERER_VULKAN, "EMP_RENDERER_VULKAN");
    }
    if (EMP_HAS_SOFTWARE) {
        check_software(&counts);
        check_automatic(&counts);
    } else {
        check_missing(&counts, EMP_RENDERER_SOFTWARE, "EMP_RENDERER_SOFTWARE");
        check_vulkan(&counts, EMP_RENDERER_AUTO); /* There is no fallback. */
    }
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
