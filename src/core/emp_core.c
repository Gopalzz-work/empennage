#include <emp_internal/assert.h>
#include <emp_internal/core.h>
#include <emp_internal/system.h>

#include <lvgl.h>

/* LVGL has one global state, thus Empennage has one also. */
static bool accepts_calls;
static emp_result_t last_error;

/* Each thread has its own copy. Only the thread that started Empennage has the value true. */
static _Thread_local bool is_ui_thread;

emp_result_t emp_core_start(const emp_config_t *config)
{
    (void)config;
    if (lv_is_initialized()) {
        return EMP_ERROR_ALREADY_STARTED;
    }
    /* This call also makes the linker read emp_lvgl_memory.c before the LVGL library, which needs it. */
    if (lv_mem_test_core() != LV_RESULT_OK) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_init();
    is_ui_thread = true;
    last_error = EMP_OK;
    return EMP_OK;
}

void emp_core_stop(void)
{
    lv_deinit();
    emp_system_set_reduced_motion(false);
    emp_system_set_frame_period(0);
    accepts_calls = false;
    is_ui_thread = false;
}

void emp_core_accept_calls(bool accepts)
{
    accepts_calls = accepts;
}

emp_result_t emp_check_ui_call(void)
{
    if (!accepts_calls) {
        return EMP_ERROR_NOT_STARTED;
    }
    emp_assert(is_ui_thread, "Only the UI thread can call this function. Use emp_post on other threads.");
    return is_ui_thread ? EMP_OK : EMP_ERROR_WRONG_THREAD;
}

void emp_error_set(emp_result_t error)
{
    if (!accepts_calls || is_ui_thread) {
        last_error = error;
    }
}

/* Before emp_start, a create function sets the value EMP_ERROR_NOT_STARTED. */
emp_result_t emp_last_error(void)
{
    const emp_result_t check = emp_check_ui_call();
    return check == EMP_ERROR_WRONG_THREAD ? check : last_error;
}
