/* The round corners of a backdrop blur.
 *
 * LVGL 9.6.1 blurs the full rectangle behind a widget: lv_obj.c writes a radius of 0 into the drawing task, and not the
 * radius of the widget. The style module corrects the task before a renderer sees it. */

#include "style_private.h"

static bool has_backdrop(const emp_sheet_t *sheet)
{
    bool found = false;
    for (size_t i = 0; i < sheet->block_count && !found; i++) {
        lv_style_value_t value;
        found = lv_style_get_prop(&sheet->blocks[i].style, LV_STYLE_BLUR_BACKDROP, &value) == LV_STYLE_RES_FOUND;
    }
    return found;
}

static void round_corners(lv_event_t *event)
{
    lv_draw_blur_dsc_t *blur = lv_draw_task_get_blur_dsc(lv_event_get_draw_task(event));
    if (blur != NULL && blur->base.part == LV_PART_MAIN) {
        blur->corner_radius = lv_obj_get_style_radius(lv_event_get_current_target_obj(event), LV_PART_MAIN);
    }
}

emp_result_t emp_backdrop_watch(lv_obj_t *widget, const emp_sheet_t *sheet)
{
    if (!has_backdrop(sheet)) {
        return EMP_OK;
    }
    const uint32_t event_count = lv_obj_get_event_count(widget);
    for (uint32_t i = 0; i < event_count; i++) {
        if (lv_event_dsc_get_cb(lv_obj_get_event_dsc(widget, i)) == round_corners) {
            return EMP_OK;
        }
    }
    if (lv_obj_add_event_cb(widget, round_corners, LV_EVENT_DRAW_TASK_ADDED, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_set_send_draw_task_events(widget, true);
    return EMP_OK;
}
