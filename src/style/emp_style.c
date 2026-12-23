#include <emp_internal/style.h>

emp_result_t emp_style_start(const emp_config_t *config)
{
    (void)config;
    return EMP_OK;
}

void emp_style_stop(void)
{
}

emp_result_t emp_style_apply(lv_obj_t *widget, const emp_style_t *style)
{
    return emp_style_apply_part(widget, LV_PART_MAIN, style);
}

emp_result_t emp_style_apply_part(lv_obj_t *widget, lv_part_t part, const emp_style_t *style)
{
    (void)widget;
    (void)part;
    (void)style;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_style_remove(lv_obj_t *widget, const emp_style_t *style)
{
    (void)widget;
    (void)style;
    return EMP_ERROR_NOT_SUPPORTED;
}
