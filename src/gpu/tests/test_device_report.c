/* The device report. This command shows it: ctest --test-dir <build folder> -R gpu_device_report -V */

#include <empennage/renderer.h>
#include <empennage/testkit.h>
#include <stdio.h>

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_test_start(NULL) == EMP_OK, "Vulkan starts again after a stop");
    emp_renderer_info_t info = {0};
    emp_check(emp_renderer_info(&info) == EMP_OK, "the app can ask for the renderer");
    emp_check(info.renderer == EMP_RENDERER_VULKAN, "Vulkan draws the UI");
    emp_check(info.device[0] != '\0', "the report contains the name of the GPU");
    emp_check(info.driver[0] != '\0', "the report contains the name of the driver");
    (void)printf("GPU: %s\nDriver: %s\nDual-source blending: %s\n", info.device, info.driver,
                 info.dual_source_blending ? "yes" : "no");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
