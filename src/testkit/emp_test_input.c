#include <empennage/testkit.h>

emp_result_t emp_test_mouse_move(float x, float y)
{
    (void)x;
    (void)y;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_mouse_button(bool pressed)
{
    (void)pressed;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_mouse_wheel(float steps)
{
    (void)steps;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_click(lv_obj_t *widget)
{
    (void)widget;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_touch(uint32_t finger, bool pressed, float x, float y)
{
    (void)finger;
    (void)pressed;
    (void)x;
    (void)y;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_key(uint32_t key, uint32_t modifiers)
{
    (void)key;
    (void)modifiers;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_text(const char *text)
{
    (void)text;
    return EMP_ERROR_NOT_SUPPORTED;
}
