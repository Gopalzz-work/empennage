#include <emp_internal/core.h>
#include <empennage/slider.h>

lv_obj_t *emp_slider_create(lv_obj_t *parent, const emp_slider_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_slider_set_value(lv_obj_t *slider, double value)
{
    (void)slider;
    (void)value;
    return EMP_ERROR_NOT_SUPPORTED;
}

double emp_slider_value(const lv_obj_t *slider)
{
    (void)slider;
    return 0;
}
