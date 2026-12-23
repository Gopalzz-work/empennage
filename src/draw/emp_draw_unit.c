/* The LVGL draw unit. This file includes a private header of LVGL (ADR-0003), thus a new version of LVGL can change it. */

#include "draw_private.h"

#include <emp_internal/log.h>

#include <src/draw/lv_draw_private.h>

enum { UNIT_ID = 20 }; /* The software renderer has 1. The other units of LVGL have 2 to 10. */

static uint32_t reported_types; /* One bit for each type of draw task that is in the log already */

/* The unit takes each task. LVGL then does not give it to the software renderer, which has no image to draw into. */
static int32_t evaluate(lv_draw_unit_t *unit, lv_draw_task_t *task)
{
    (void)unit;
    task->preference_score = 0;
    task->preferred_draw_unit_id = UNIT_ID;
    return 0;
}

/* Returns false if the renderer does not support the task. The type of the task gives the type of its descriptor. */
static bool draw(emp_draw_frame_t *frame, lv_draw_task_t *task)
{
    switch (task->type) {
    case LV_DRAW_TASK_TYPE_FILL:
        return emp_draw_fill(frame, task->draw_dsc, &task->area, &task->clip_area);
    case LV_DRAW_TASK_TYPE_BORDER:
        return emp_draw_border(frame, task->draw_dsc, &task->area, &task->clip_area);
    case LV_DRAW_TASK_TYPE_BOX_SHADOW:
        return emp_draw_box_shadow(frame, task->draw_dsc, &task->area, &task->clip_area);
    case LV_DRAW_TASK_TYPE_IMAGE:
        return emp_draw_image(frame, task->draw_dsc, &task->area, &task->clip_area);
    case LV_DRAW_TASK_TYPE_LINE:
        return emp_draw_line(frame, task->draw_dsc, &task->clip_area);
    case LV_DRAW_TASK_TYPE_ARC:
        return emp_draw_arc(frame, task->draw_dsc, &task->area, &task->clip_area);
    case LV_DRAW_TASK_TYPE_TRIANGLE:
        return emp_draw_triangle(frame, task->draw_dsc, &task->clip_area);
    default:
        return false;
    }
}

static void report_unsupported(const lv_draw_task_t *task)
{
#ifdef NDEBUG
    (void)task;
#else
    const uint32_t type_bit = 1U << ((uint32_t)task->type & 31U);
    if ((reported_types & type_bit) == 0U) {
        reported_types |= type_bit;
        emp_log(EMP_LOG_ERROR, "The Vulkan renderer cannot draw an LVGL draw task of the type %d or one of its values.",
                (int)task->type);
    }
#endif
}

/* LVGL calls it after each new task and at the end of an area. The unit draws the waiting tasks of the layer in their
 * order. A blocked task waits for a different layer, and all later tasks must wait for it. */
static int32_t dispatch(lv_draw_unit_t *unit, lv_layer_t *layer)
{
    (void)unit;
    int32_t count = 0;
    /* LVGL has one list of tasks for a layer, and nobody adds a task during this loop. */
    for (lv_draw_task_t *task = layer->draw_task_head; task != NULL; task = task->next) {
        if (task->state == LV_DRAW_TASK_STATE_FINISHED || task->state == LV_DRAW_TASK_STATE_FAILED) {
            continue;
        }
        if (task->state != LV_DRAW_TASK_STATE_WAITING) {
            break;
        }
        /* Only the layer of the display has an image. */
        emp_draw_frame_t *frame =
            layer->parent == NULL ? emp_draw_frame(layer->display, &layer->phy_clip_area) : NULL;
        const bool supported = layer->parent == NULL && (frame == NULL || draw(frame, task));
        if (!supported) {
            report_unsupported(task);
        }
        task->state = supported ? LV_DRAW_TASK_STATE_FINISHED : LV_DRAW_TASK_STATE_FAILED;
        count++;
    }
    if (count == 0) {
        return LV_DRAW_UNIT_IDLE;
    }
    lv_draw_dispatch_request(); /* LVGL then removes the completed tasks. */
    return count;
}

/* LVGL sends an event with the source when the app calls lv_image_cache_drop. */
static void handle_event(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_INVALIDATE_AREA) {
        emp_draw_forget_image(lv_event_get_param(event));
    }
}

emp_result_t emp_draw_unit_start(void)
{
    reported_types = 0;
    lv_draw_unit_t *unit = lv_draw_create_unit(sizeof(*unit));
    if (unit == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    unit->name = "Empennage Vulkan";
    unit->evaluate_cb = evaluate;
    unit->dispatch_cb = dispatch;
    unit->event_cb = handle_event;
    return EMP_OK;
}
