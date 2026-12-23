/* The app reads the setting for reduced motion from the system. */

#include <emp_internal/system.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static bool is_expected(void)
{
    BOOL has_animations = TRUE;
    return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &has_animations, 0) != FALSE &&
           emp_system_reduced_motion() == (has_animations == FALSE);
}
#else
/* The value depends on the desktop. The variable tells the test what the desktop answers. */
#include <stdlib.h>
#include <string.h>

static bool is_expected(void)
{
    const char *expected = getenv("EMP_TEST_EXPECT_REDUCED_MOTION");
    return expected == NULL || emp_system_reduced_motion() == (strcmp(expected, "1") == 0);
}
#endif

int main(void)
{
    const emp_config_t config = {.renderer = EMP_RENDERER_SOFTWARE};
    emp_check(emp_start(&config) == EMP_OK, "the app starts");
    emp_check(is_expected(), "the app has the setting of the system");
    emp_check(emp_stop() == EMP_OK, "the app stops");
    emp_check(!emp_system_reduced_motion(), "the setting ends with the app");
    return emp_check_exit_code();
}
