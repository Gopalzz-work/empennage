/* The private facts of LVGL about a widget. */

#include <emp_internal/widget_use.h>

#include <src/core/lv_obj_private.h>
#include <src/misc/lv_event_private.h>

bool emp_widget_runs_callback(const lv_obj_t *widget)
{
    return widget->spec_attr != NULL && widget->spec_attr->event_list.is_traversing;
}

bool emp_widget_is_deleting(const lv_obj_t *widget)
{
    return widget->is_deleting != 0U;
}

bool emp_callback_is_removed(const lv_event_dsc_t *callback)
{
    return ((unsigned int)callback->filter & (unsigned int)LV_EVENT_MARKED_DELETING) != 0U;
}

bool emp_callback_gets(const lv_event_dsc_t *callback, lv_event_code_t code)
{
    const unsigned int filter = (unsigned int)callback->filter & ~(unsigned int)LV_EVENT_PREPROCESS;
    return !emp_callback_is_removed(callback) && (filter == (unsigned int)LV_EVENT_ALL || filter == (unsigned int)code);
}
