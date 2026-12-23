#include <emp_internal/input.h>
#include <empennage/key.h>

#include <stddef.h>

emp_result_t emp_window_input(emp_window_t *window, const emp_input_t *input)
{
    (void)window;
    (void)input;
    return EMP_ERROR_NOT_SUPPORTED;
}

lv_group_t *emp_display_focus_group(const lv_display_t *display)
{
    (void)display;
    return NULL;
}

emp_result_t emp_display_set_focus_group(lv_display_t *display, lv_group_t *group)
{
    (void)display;
    (void)group;
    return EMP_ERROR_NOT_SUPPORTED;
}

uint32_t emp_key_modifiers(void)
{
    return 0;
}
