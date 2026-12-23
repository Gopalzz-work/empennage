/* The LVGL draw unit. This file includes private headers of LVGL (ADR-0003), thus a new version of LVGL can change it. */

#include "draw_private.h"

#include <emp_internal/log.h>
#include <emp_internal/render_driver.h>

#include <src/draw/lv_draw_label_private.h>
#include <src/draw/lv_draw_private.h>

enum {
    UNIT_ID = 20, /* The software renderer has 1. The other units of LVGL have 2 to 10. */
    LAYER_DEPTH_MAX = 256
};

static bool is_active; /* The Vulkan renderer runs. LVGL cannot remove a draw unit, and the software renderer can replace Vulkan. */
static uint32_t reported_types; /* One bit for each type of draw task that is in the log already */

/* LVGL gives draw_text_part no pointer of the caller, thus these values of the active text are here. */
static emp_draw_frame_t *text_frame;
static lv_area_t text_clip; /* The text can change only these pixels. */
static bool text_supported;
static bool text_has_images; /* The renderer made the missing images of the text already. */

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
    if (is_active && is_on_display(task->target_layer)) {
        task->preference_score = 0;
        task->preferred_draw_unit_id = UNIT_ID;
    }
    return 0;
}

/* --- Text --- */

/* No font has the character. LVGL then shows a rectangle, but only in a label. */
static bool draw_placeholder(const lv_draw_glyph_dsc_t *letter)
{
    lv_draw_border_dsc_t border;
    lv_draw_border_dsc_init(&border);
    border.color = letter->color;
    border.opa = letter->opa;
    border.width = 1;
    return letter->bg_coords == NULL || emp_draw_border(text_frame, &border, letter->bg_coords, &text_clip);
}

/* Returns false for a colored image or an outline. */
static bool has_coverage(const lv_draw_glyph_dsc_t *letter)
{
    return letter->format > LV_FONT_GLYPH_FORMAT_NONE && letter->format < LV_FONT_GLYPH_FORMAT_IMAGE;
}

static emp_draw_glyph_t glyph_of(const lv_draw_glyph_dsc_t *letter)
{
    const lv_font_glyph_dsc_t *source = letter->g;
    const lv_area_t *box = letter->letter_coords;
    const lv_point_t pen = {box->x1 - source->ofs_x, box->y1 + source->box_h + source->ofs_y};
    return (emp_draw_glyph_t){
        .source = letter->g,
        .buffer = letter->_draw_buf,
        .pen = pen,
        .pivot = {pen.x + letter->pivot.x, pen.y},
        .rotation = letter->rotation,
        .color = letter->color,
        .opa = letter->opa,
    };
}

static void make_text_part(lv_draw_task_t *task, lv_draw_glyph_dsc_t *letter, lv_draw_fill_dsc_t *fill,
                           const lv_area_t *fill_area)
{
    (void)task;
    (void)fill;
    (void)fill_area;
    if (letter != NULL && has_coverage(letter)) {
        const emp_draw_glyph_t glyph = glyph_of(letter);
        emp_draw_make_glyph(text_frame, &glyph);
    }
}

/* At the first missing image, the renderer makes all images of the text. The pass thus stops only one time for a text. */
static void make_images(lv_draw_task_t *task, const emp_draw_glyph_t *glyph)
{
    if (!text_has_images && task->type == LV_DRAW_TASK_TYPE_LABEL) {
        lv_draw_label_iterate_characters(task, task->draw_dsc, &task->area, make_text_part);
    }
    text_has_images = true;
    /* If the text is larger than the glyph texture, the loop above removed this image again. */
    emp_draw_make_glyph(text_frame, glyph);
    if (!text_frame->in_pass) {
        emp_draw_pass_resume(text_frame);
    }
}

static bool draw_letter(lv_draw_task_t *task, const lv_draw_glyph_dsc_t *letter)
{
    if (letter->format == LV_FONT_GLYPH_FORMAT_NONE) {
        return draw_placeholder(letter);
    }
    if (!has_coverage(letter)) {
        return false;
    }
    const emp_draw_glyph_t glyph = glyph_of(letter);
    if (!emp_draw_glyph(text_frame, &glyph, &text_clip)) {
        make_images(task, &glyph);
        (void)emp_draw_glyph(text_frame, &glyph, &text_clip); /* emp_draw_text_end reports a missing image. */
    }
    return true;
}

/* LVGL calculates the lines of the text and calls this function for each letter, selection and underline. */
static void draw_text_part(lv_draw_task_t *task, lv_draw_glyph_dsc_t *letter, lv_draw_fill_dsc_t *fill,
                           const lv_area_t *fill_area)
{
    if (letter != NULL && !draw_letter(task, letter)) {
        text_supported = false;
    }
    if (fill != NULL && fill_area != NULL && !emp_draw_fill(text_frame, fill, fill_area, &text_clip)) {
        text_supported = false;
    }
}

static bool draw_label(emp_draw_frame_t *frame, lv_draw_task_t *task)
{
    text_frame = frame;
    text_clip = task->clip_area;
    text_supported = true;
    text_has_images = false;
    /* LVGL skips the letters outside the clip area, but it knows only their grayscale images. A subpixel image is up to one
     * pixel wider at each side. */
    lv_area_increase(&task->clip_area, 1, 0);
    lv_draw_label_iterate_characters(task, task->draw_dsc, &task->area, draw_text_part);
    task->clip_area = text_clip;
    return text_supported;
}

static bool draw_single_letter(emp_draw_frame_t *frame, lv_draw_task_t *task)
{
    const lv_draw_letter_dsc_t *source = task->draw_dsc;
    lv_draw_glyph_dsc_t letter;
    lv_draw_glyph_dsc_init(&letter);
    letter.color = source->color;
    letter.opa = source->opa;
    letter.rotation = source->rotation;
    letter.pivot = source->pivot;
    text_frame = frame;
    text_clip = task->clip_area;
    text_supported = true;
    text_has_images = false;
    const lv_point_t position = {task->area.x1, task->area.y1};
    lv_draw_unit_draw_letter(task, &letter, &position, source->font, source->unicode, draw_text_part);
    if (letter._draw_buf != NULL) {
        lv_draw_buf_destroy(letter._draw_buf);
    }
    return text_supported;
}

bool emp_draw_lvgl_glyph_image(const emp_draw_glyph_t *glyph, emp_glyph_image_t *image)
{
    lv_font_glyph_dsc_t *source = glyph->source;
    const lv_draw_buf_t *buffer = lv_font_get_glyph_bitmap(source, glyph->buffer);
    if (buffer == NULL || buffer->header.cf != LV_COLOR_FORMAT_A8 || buffer->header.stride < source->box_w ||
        buffer->header.h < source->box_h) {
        return false;
    }
    *image = (emp_glyph_image_t){
        .left = source->ofs_x,
        .top = source->ofs_y + source->box_h,
        .width = source->box_w,
        .height = source->box_h,
        .stride = buffer->header.stride,
        .pixels = buffer->data,
    };
    return true;
}

/* --- Draw tasks --- */

/* Returns false if the renderer does not support the task. The type of the task gives the type of its descriptor. */
static bool draw(emp_draw_frame_t *frame, lv_draw_task_t *task)
{
    const lv_area_t *area = &task->area;
    const lv_area_t *clip = &task->clip_area;
    switch (task->type) {
    case LV_DRAW_TASK_TYPE_FILL:
        return emp_draw_fill(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_BORDER:
        return emp_draw_border(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_BOX_SHADOW:
        return emp_draw_box_shadow(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_IMAGE:
        return emp_draw_image(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_LAYER:
        return emp_draw_layer(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_MASK_RECTANGLE:
        return emp_draw_mask(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_BLUR:
        return emp_draw_blur(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_LINE:
        return emp_draw_line(frame, task->draw_dsc, clip);
    case LV_DRAW_TASK_TYPE_ARC:
        return emp_draw_arc(frame, task->draw_dsc, area, clip);
    case LV_DRAW_TASK_TYPE_TRIANGLE:
        return emp_draw_triangle(frame, task->draw_dsc, clip);
    case LV_DRAW_TASK_TYPE_LABEL:
        return draw_label(frame, task);
    case LV_DRAW_TASK_TYPE_LETTER:
        return draw_single_letter(frame, task);
    default:
        return false;
    }
}

/* The areas of a task are on the display, and the drawing functions need positions in the image of the layer. */
static bool draw_in_layer(emp_draw_frame_t *frame, lv_draw_task_t *task)
{
    const lv_point_t origin = frame->surface.origin;
    lv_area_move(&task->area, -origin.x, -origin.y);
    lv_area_move(&task->clip_area, -origin.x, -origin.y);
    const bool supported = draw(frame, task);
    lv_area_move(&task->area, origin.x, origin.y);
    lv_area_move(&task->clip_area, origin.x, origin.y);
    return supported;
}

static void report_unsupported(const lv_draw_task_t *task)
{
#ifdef NDEBUG
    (void)task;
#else
    const uint32_t type_bit = 1U << ((uint32_t)task->type & 31U);
    if ((reported_types & type_bit) == 0U) {
        reported_types |= type_bit;
        emp_log(EMP_LOG_ERROR, EMP_UNSUPPORTED_PREFIX "an LVGL draw task of the type %d, or one of its values.",
                (int)task->type);
    }
#endif
}

/* LVGL calls it after each new task and at the end of an area. The unit draws the waiting tasks of the layer in their
 * order. A blocked task waits for a different layer, and all later tasks must wait for it. */
static int32_t dispatch(lv_draw_unit_t *unit, lv_layer_t *layer)
{
    (void)unit;
    if (!is_active || !is_on_display(layer)) {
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
        const bool supported = frame == NULL || draw_in_layer(frame, task);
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
    is_active = true;
    return EMP_OK;
}

void emp_draw_unit_stop(void)
{
    is_active = false;
}
