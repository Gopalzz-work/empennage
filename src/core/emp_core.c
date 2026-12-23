#include <empennage/core.h>

#include <lvgl.h>
#include <stdbool.h>

/* LVGL has one global state, thus Empennage has one also. */
static bool started;

emp_result_t emp_start(void)
{
    if (lv_is_initialized()) {
        return EMP_ERROR_ALREADY_STARTED;
    }
    /* This call also makes the linker read emp_lvgl_memory.c before the LVGL library, which needs it. */
    if (lv_mem_test_core() != LV_RESULT_OK) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_init();
    started = true;
    return EMP_OK;
}

emp_result_t emp_stop(void)
{
    if (!started) {
        return EMP_ERROR_NOT_STARTED;
    }
    lv_deinit();
    started = false;
    return EMP_OK;
}
