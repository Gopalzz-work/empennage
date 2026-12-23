/* The passes of a frame, and the batch of items that waits for its draw command. */

#include "draw_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>

#include <string.h>

enum { BATCH_SIZE = 32 * 1024 }; /* bytes */

/* Each vertex shader has these push constants. */
typedef struct push_constants {
    float pixel_width; /* the size of one pixel. The image goes from -1 to 1, thus this is 2 / size. */
    float pixel_height;
} push_constants_t;

static PFN_vkCmdDraw draw_command;

/* The items of the active pass that the renderer did not record yet. They have the same pipeline and texture, thus one
 * command draws them. Only one display draws at a time. */
static unsigned char items[BATCH_SIZE];
static size_t items_size; /* bytes in use */
static uint32_t item_count;
static const emp_gpu_pipeline_t *items_pipeline;
static const emp_gpu_texture_t *items_texture;

static uint32_t lost_count; /* the items of the active frame that the renderer cannot draw */

emp_result_t emp_draw_batch_start(void)
{
    items_size = 0;
    item_count = 0;
    lost_count = 0;
    draw_command = (PFN_vkCmdDraw)emp_gpu_function("vkCmdDraw");
    return draw_command != NULL ? EMP_OK : EMP_ERROR_GPU;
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
        const push_constants_t constants = {2.0f / (float)frame->surface.width, 2.0f / (float)frame->surface.height};
        emp_gpu_bind(&frame->gpu, items_pipeline, items_texture);
        emp_gpu_push(&frame->gpu, &constants, sizeof(constants));
        draw_command(frame->gpu.commands, 4, item_count, 0, 0);
    } else {
        lost_count += item_count;
    }
    items_size = 0;
    item_count = 0;
}

void emp_draw_add(emp_draw_frame_t *frame, const emp_gpu_pipeline_t *pipeline, const emp_gpu_texture_t *texture,
                  const void *item, size_t size)
{
    emp_assert(frame->in_pass, "The pass started.");
    emp_assert(size <= sizeof(items), "The batch has space for one item.");
    if (!frame->in_pass || size > sizeof(items)) {
        return;
    }
    if (pipeline != items_pipeline || texture != items_texture || size > sizeof(items) - items_size) {
        emp_draw_flush(frame);
        items_pipeline = pipeline;
        items_texture = texture;
    }
    (void)memcpy(&items[items_size], item, size);
    items_size += size;
    item_count++;
}

void emp_draw_batch_end(void)
{
    if (lost_count > 0U) {
        emp_log(EMP_LOG_ERROR, "A frame has too many items. %u of them are not visible.", (unsigned int)lost_count);
        lost_count = 0;
    }
}
