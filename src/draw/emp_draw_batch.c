/* The passes of a frame, and the batch of items that waits for its draw command. */

#include "draw_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>

#include <string.h>

enum { BATCH_SIZE = 32 * 1024 }; /* bytes */

static PFN_vkCmdDraw draw_command;

/* The items of the active pass that the renderer did not record yet. They have the same pipeline and texture, thus one
 * command draws them. Only one display draws at a time. */
static unsigned char items[BATCH_SIZE];
static size_t items_size; /* bytes in use */
static uint32_t item_count;
static const emp_gpu_pipeline_t *items_pipeline;
static const emp_gpu_texture_t *items_texture;

static uint32_t frame_number; /* emp_draw_batch_end increases it. It identifies the frame of an error. */
static uint32_t lost_count; /* the items of the active frame that the renderer cannot draw */

emp_result_t emp_draw_batch_start(void)
{
    items_size = 0;
    item_count = 0;
    lost_count = 0;
    draw_command = (PFN_vkCmdDraw)emp_gpu_function("vkCmdDraw");
    return draw_command != NULL ? EMP_OK : EMP_ERROR_GPU;
}

/* --- Pipelines --- */

emp_result_t emp_draw_pipeline_make(emp_draw_pipeline_t *pipeline)
{
    if (pipeline->made != NULL) {
        return EMP_OK;
    }
    if (pipeline->error != EMP_OK && pipeline->failed_frame == frame_number) {
        return pipeline->error; /* A frame can have thousands of items, and each try can be slow. */
    }
    emp_gpu_pipeline_desc_t desc = pipeline->desc;
    desc.push_constant_size = EMP_DRAW_PUSH_CONSTANTS_SIZE;
    desc.target_format = EMP_GPU_TARGET_FORMAT;
    pipeline->error = emp_gpu_pipeline_create(&desc, &pipeline->made);
    pipeline->failed_frame = frame_number;
    return pipeline->error;
}

void emp_draw_pipeline_destroy(emp_draw_pipeline_t *pipeline)
{
    emp_gpu_pipeline_destroy(pipeline->made);
    pipeline->made = NULL;
    pipeline->error = EMP_OK;
}

/* --- Passes --- */

void emp_draw_pass_begin(emp_draw_frame_t *frame, const emp_draw_surface_t *surface, bool clear)
{
    emp_assert(!frame->in_pass, "The last pass ended.");
    frame->surface = *surface;
    const emp_result_t result = emp_gpu_pass_begin(&frame->gpu, surface->texture, surface->area, clear);
    emp_assert(result == EMP_OK, "The texture of a pass is a render target.");
    frame->in_pass = result == EMP_OK;
}

void emp_draw_pass_end(emp_draw_frame_t *frame)
{
    if (frame->in_pass) {
        emp_draw_flush(frame);
        emp_gpu_pass_end(&frame->gpu);
        frame->in_pass = false;
    }
}

void emp_draw_pass_resume(emp_draw_frame_t *frame)
{
    const emp_draw_surface_t surface = frame->surface;
    emp_draw_pass_begin(frame, &surface, false);
}

/* --- Batch --- */

void emp_draw_flush(emp_draw_frame_t *frame)
{
    if (item_count == 0U) {
        return;
    }
    void *data = NULL;
    if (emp_gpu_instances(&frame->gpu, items_size, &data) == EMP_OK) {
        (void)memcpy(data, items, items_size);
        const float pixel_size[] = {2.0f / (float)frame->surface.width, 2.0f / (float)frame->surface.height};
        emp_gpu_bind(&frame->gpu, items_pipeline, items_texture);
        emp_gpu_push(&frame->gpu, pixel_size, EMP_DRAW_PUSH_CONSTANTS_SIZE);
        draw_command(frame->gpu.commands, 4, item_count, 0, 0);
    } else {
        lost_count += item_count;
    }
    items_size = 0;
    item_count = 0;
}

void emp_draw_add(emp_draw_frame_t *frame, emp_draw_pipeline_t *pipeline, const emp_gpu_texture_t *texture,
                  const void *item, size_t size)
{
    emp_assert(frame->in_pass, "The pass started.");
    emp_assert(size <= sizeof(items), "The batch has space for one item.");
    if (!frame->in_pass || size > sizeof(items) || emp_draw_pipeline_make(pipeline) != EMP_OK) {
        return;
    }
    if (pipeline->made != items_pipeline || texture != items_texture || size > sizeof(items) - items_size) {
        emp_draw_flush(frame);
        items_pipeline = pipeline->made;
        items_texture = texture;
    }
    (void)memcpy(&items[items_size], item, size);
    items_size += size;
    item_count++;
}

bool emp_draw_visible(const lv_area_t *bounds, const lv_area_t *clip, float visible[4])
{
    const int32_t left = LV_MAX(bounds->x1, clip->x1);
    const int32_t top = LV_MAX(bounds->y1, clip->y1);
    const int32_t right = LV_MIN(bounds->x2, clip->x2);
    const int32_t bottom = LV_MIN(bounds->y2, clip->y2);
    visible[0] = (float)left;
    visible[1] = (float)top;
    visible[2] = (float)(right - left + 1);
    visible[3] = (float)(bottom - top + 1);
    return left <= right && top <= bottom;
}

void emp_draw_batch_end(void)
{
    frame_number++;
    if (lost_count > 0U) {
        emp_log(EMP_LOG_ERROR, "The GPU has no memory for %u items of a frame. They are not visible.",
                (unsigned int)lost_count);
        lost_count = 0;
    }
}
