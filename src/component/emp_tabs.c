#include <emp_internal/core.h>
#include <empennage/tabs.h>

lv_obj_t *emp_tabs_create(lv_obj_t *parent, const emp_tabs_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

lv_obj_t *emp_tabs_panel(const lv_obj_t *tabs, uint32_t index)
{
    (void)tabs;
    (void)index;
    return NULL;
}

emp_result_t emp_tabs_set_selected(lv_obj_t *tabs, uint32_t index)
{
    (void)tabs;
    (void)index;
    return EMP_ERROR_NOT_SUPPORTED;
}

uint32_t emp_tabs_selected(const lv_obj_t *tabs)
{
    (void)tabs;
    return 0;
}
