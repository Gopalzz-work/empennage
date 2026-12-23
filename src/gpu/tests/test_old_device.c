/* A computer without Vulkan 1.3 gives an error with the reason. The test needs no Vulkan driver. */

#include <SDL3/SDL_hints.h>
#include <empennage/log.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char messages[2048];
static size_t messages_length;

static void keep_errors(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    const size_t rest = sizeof(messages) - messages_length;
    if (level == EMP_LOG_ERROR && strlen(message) + 1U < rest) {
        const int length = snprintf(messages + messages_length, rest, "%s\n", message);
        messages_length += length > 0 ? (size_t)length : 0U;
    }
}

/* Starts the test app with this Vulkan library. The library is a file name or a path. */
static emp_result_t start_with(const char *library)
{
    messages[0] = '\0';
    messages_length = 0;
    emp_check(SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, library), "the test selects the Vulkan library");
    return emp_test_start(&(emp_test_desc_t){.config.renderer = EMP_RENDERER_VULKAN});
}

int main(void)
{
    emp_log_set(keep_errors, NULL);

    emp_check(start_with("a_library_that_does_not_exist") == EMP_ERROR_NO_VULKAN, "the start fails without a library");
    emp_check(strstr(messages, "a_library_that_does_not_exist") != NULL, "the log names the missing library");

    const char *old_vulkan = getenv("EMP_TEST_OLD_VULKAN");
    emp_check(old_vulkan != NULL, "CTest gives the path of the old Vulkan library");
    emp_check(start_with(old_vulkan) == EMP_ERROR_NO_VULKAN, "the start fails with an old device");
    emp_check(strstr(messages, "Old GPU") != NULL, "the log names the device");
    emp_check(strstr(messages, "Vulkan 1.2") != NULL, "the log contains the version of the device");
    emp_check(strstr(messages, "Vulkan 1.3") != NULL, "the log contains the necessary version");
    emp_check(!lv_is_initialized(), "nothing runs after the failure");

    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
