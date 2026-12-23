/* The LVGL draw unit. This file includes a private header of LVGL (ADR-0003), thus a new version of LVGL can change it. */

#include "draw_private.h"

#include <emp_internal/log.h>

#include <src/draw/lv_draw_private.h>

enum {
    UNIT_ID = 20, /* The software renderer has 1. The other units of LVGL have 2 to 10. */
    LAYER_DEPTH_MAX = 256
};

static uint32_t reported_types; /* One bit for each type of draw task that is in the log already */

/* Returns false if the layer, or the layer that contains it, is an image in the memory of the app, for example a canvas. */
static bool is_on_display(const lv_layer_t *layer)
{
    for (int i = 0; i < LAYER_DEPTH_MAX && layer->parent != NULL; i++) {
        layer = layer->parent;
    }
    return layer->draw_buf == lv_display_get_buf_active(layer->display);
}

/* The unit takes each task for a display. LVGL then does not give it to the software renderer, which has no image to draw
 * into. The software renderer draws into the memory of the app, because the app can read these pixels at any time. */
static int32_t evaluate(lv_draw_unit_t *unit, lv_draw_task_t *task)
{
    (void)unit;
    if (is_on_display(task->target_layer)) {
        task->preference_score = 0;
        task->preferred_draw_unit_id = UNIT_ID;
    }
    return 0;
}

/* Returns false if the renderer does not support the task. The type of the task gives the type of its descriptor. */
static bool draw(emp_draw_frame_t *frame, const lv_draw_task_t *task)
{
    /* The areas of the task are on the display, and the functions need positions in the image of the layer. */
    const lv_point_t origin = frame->surface.origin;
    lv_area_t area = task->area;
    lv_area_t clip = task->clip_area;
    lv_area_move(&area, -origin.x, -origin.y);
    lv_area_move(&clip, -origin.x, -origin.y);
    switch (task->type) {
    case LV_DRAW_TASK_TYPE_FILL:
        return emp_draw_fill(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_BORDER:
        return emp_draw_border(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_BOX_SHADOW:
        return emp_draw_box_shadow(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_IMAGE:
        return emp_draw_image(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_LAYER:
        return emp_draw_layer(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_MASK_RECTANGLE:
        return emp_draw_mask(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_BLUR:
        return emp_draw_blur(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_LINE:
        return emp_draw_line(frame, task->draw_dsc, &clip);
    case LV_DRAW_TASK_TYPE_ARC:
        return emp_draw_arc(frame, task->draw_dsc, &area, &clip);
    case LV_DRAW_TASK_TYPE_TRIANGLE:
        return emp_draw_triangle(frame, task->draw_dsc, &clip);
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
    if (!is_on_display(layer)) {
        return LV_DRAW_UNIT_IDLE;
    }
    int32_t count = 0;
    /* LVGL has one list of tasks for a layer, and nobody adds a task during this loop. */
    for (lv_draw_task_t *task = layer->draw_task_head; task != NULL; task = task->next) {
        if (task->state == LV_DRAW_TASK_STATE_FINISHED || task->state == LV_DRAW_TASK_STATE_FAILED) {
            continue;
        }
        if (task->state != LV_DRAW_TASK_STATE_WAITING) {
            break;
        }
        emp_draw_frame_t *frame = emp_draw_frame(layer);
        const bool supported = frame == NULL || draw(frame, task);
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

/* LVGL sends LV_EVENT_INVALIDATE_AREA with an image source when the app calls lv_image_cache_drop, and
 * LV_EVENT_CHILD_DELETED with a layer that it deletes. */
static void handle_event(lv_event_t *event)
{
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_INVALIDATE_AREA) {
        emp_draw_forget_image(lv_event_get_param(event));
    } else if (code == LV_EVENT_CHILD_DELETED) {
        emp_draw_return_texture(lv_event_get_param(event));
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
