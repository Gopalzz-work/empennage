/* Blurs a part of the image that the active pass draws. The steps are:
 *   1. Copy the area to a texture, because a pass cannot read its own image.
 *   2. Blur the rows of the copy, and write the result to a second texture. A strong blur makes this result smaller.
 *   3. Blur the columns of the second texture, and write the result to a free part of the first texture.
 *   4. Draw the result into the area. Round corners keep the original pixels.
 * The blur has the same strength as that of LVGL. Its software renderer filters the pixels in the two directions of each
 * row and of each column. Together, these filters give each pixel the weight exp(-distance / length). */

#include "draw_private.h"

#include "shaders/generated/blur_frag.h"
#include "shaders/generated/blur_mix_frag.h"
#include "shaders/generated/blur_vert.h"

#include <math.h>

enum {
    BLOCK_SIZE_MAX = 16,
    BLOCK_COUNT_MAX = 64 /* on each side of a pixel */
};

static const float length_max = 3.0f;    /* in blocks. A blur with a larger length needs larger blocks. */
static const float lengths_used = 4.6f; /* The weight of a block at a larger distance is less than 0.01. */

/* The input of blur.vert. All lengths are pixels. */
typedef struct step {
    float area[4];   /* x, y, width and height of the pixels that the step changes */
    float source[4]; /* x, y, width and height of the pixels in the texture that the step reads */
    float box[4];    /* blur: the number of blocks on each side of a pixel
                      * mix: the center of the rounded box and one half of its size */
    float values[4]; /* blur: the direction, the size of a block, and the factor of the weight from block to block
                      * mix: the radius of the corners, and the size of a block */
} step_t;

static const VkVertexInputAttributeDescription attributes[] = {
    {.location = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(step_t, area)},
    {.location = 1, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(step_t, source)},
    {.location = 2, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(step_t, box)},
    {.location = 3, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(step_t, values)},
};

static emp_draw_pipeline_t blur_pipeline = {
    .desc = {
        .vertex = {blur_vert, sizeof(blur_vert)},
        .fragment = {blur_frag, sizeof(blur_frag)},
        .instance_size = sizeof(step_t),
        .attributes = attributes,
        .attribute_count = sizeof(attributes) / sizeof(attributes[0]),
        .blend = EMP_GPU_BLEND_NONE,
    },
};

static emp_draw_pipeline_t mix_pipeline = {
    .desc = {
        .vertex = {blur_vert, sizeof(blur_vert)},
        .fragment = {blur_mix_frag, sizeof(blur_mix_frag)},
        .instance_size = sizeof(step_t),
        .attributes = attributes,
        .attribute_count = sizeof(attributes) / sizeof(attributes[0]),
        .blend = EMP_GPU_BLEND_NONE,
    },
};

void emp_draw_blur_stop(void)
{
    emp_draw_pipeline_destroy(&mix_pipeline);
    emp_draw_pipeline_destroy(&blur_pipeline);
}

/* Returns the distance in pixels where the weight is 1 / e. The software renderer uses only each second pixel for a large
 * radius. */
static float blur_length(const lv_draw_blur_dsc_t *blur)
{
    const bool all_pixels = blur->blur_radius < 8 || blur->quality == LV_BLUR_QUALITY_PRECISION;
    const int32_t distance = all_pixels ? 1 : 2;
    const float radius = (float)(blur->blur_radius / distance);
    return -(float)distance / logf(radius / (radius + 4.0f));
}

static void write_rectangle(float values[4], const VkRect2D *rectangle)
{
    values[0] = (float)rectangle->offset.x;
    values[1] = (float)rectangle->offset.y;
    values[2] = (float)rectangle->extent.width;
    values[3] = (float)rectangle->extent.height;
}

/* Draws one step into an area of a pool texture. */
static void draw_step(emp_draw_frame_t *frame, const emp_draw_pool_texture_t *target, const VkRect2D *area,
                      const emp_draw_pool_texture_t *source, step_t *step)
{
    const emp_draw_surface_t surface = {
        .texture = target->texture, .width = target->width, .height = target->height, .area = *area};
    write_rectangle(step->area, area);
    emp_draw_pass_begin(frame, &surface, false);
    emp_draw_add(frame, &blur_pipeline, source->texture, step, sizeof(*step));
    emp_draw_pass_end(frame);
}

/* Blurs the copy. The texture of the copy has it at {0, 0}, and the result goes to the area blurred. */
static void blur_copy(emp_draw_frame_t *frame, const emp_draw_pool_texture_t *copy, VkExtent2D size,
                      const emp_draw_pool_texture_t *rows, const VkRect2D *blurred, float block_size, float length)
{
    const float factor = expf(-block_size / length);
    const float count = LV_MIN(ceilf(lengths_used * length / block_size), (float)BLOCK_COUNT_MAX);
    const VkRect2D rows_area = {.extent = blurred->extent};
    step_t step = {.box = {count}, .values = {1.0f, 0.0f, block_size, factor}};
    write_rectangle(step.source, &(VkRect2D){.extent = size});
    draw_step(frame, rows, &rows_area, copy, &step);

    step = (step_t){.box = {count}, .values = {0.0f, 1.0f, 1.0f, factor}};
    write_rectangle(step.source, &rows_area);
    draw_step(frame, copy, blurred, rows, &step);
}

/* Draws the original pixels and the blurred pixels of the copy into the active pass. */
static void draw_mix(emp_draw_frame_t *frame, const emp_draw_pool_texture_t *copy, const VkRect2D *visible,
                     const VkRect2D *blurred, float block_size, const lv_draw_blur_dsc_t *blur, const lv_area_t *area)
{
    const float x_half = (float)lv_area_get_width(area) * 0.5f;
    const float y_half = (float)lv_area_get_height(area) * 0.5f;
    step_t step = {
        .box = {(float)area->x1 + x_half, (float)area->y1 + y_half, x_half, y_half},
        .values = {LV_MIN((float)blur->corner_radius, LV_MIN(x_half, y_half)), block_size},
    };
    write_rectangle(step.area, visible);
    write_rectangle(step.source, blurred);
    emp_draw_add(frame, &mix_pipeline, copy->texture, &step, sizeof(step));
}

/* Returns false if the pass changes no pixel of the area. */
static bool visible_area(const emp_draw_frame_t *frame, const lv_area_t *area, const lv_area_t *clip,
                         VkRect2D *visible)
{
    const VkRect2D *pass = &frame->surface.area;
    const lv_area_t result = {
        .x1 = LV_MAX3(area->x1, clip->x1, pass->offset.x),
        .y1 = LV_MAX3(area->y1, clip->y1, pass->offset.y),
        .x2 = LV_MIN3(area->x2, clip->x2, pass->offset.x + (int32_t)pass->extent.width - 1),
        .y2 = LV_MIN3(area->y2, clip->y2, pass->offset.y + (int32_t)pass->extent.height - 1),
    };
    const bool is_visible = result.x1 <= result.x2 && result.y1 <= result.y2;
    if (is_visible) {
        *visible = emp_draw_area(&result);
    }
    return is_visible;
}

void emp_draw_blur(emp_draw_frame_t *frame, const lv_draw_blur_dsc_t *blur, const lv_area_t *area,
                   const lv_area_t *clip)
{
    static const char users[2] = {0}; /* Their addresses identify the two textures. */
    VkRect2D visible;
    if (blur->blur_radius <= 0 || !visible_area(frame, area, clip, &visible)) {
        return;
    }
    /* Without one of the pipelines, the last step would draw old pixels of the textures. */
    if (emp_draw_pipeline_make(&blur_pipeline) != EMP_OK || emp_draw_pipeline_make(&mix_pipeline) != EMP_OK) {
        return;
    }
    const float length = blur_length(blur);
    uint32_t block_size = 1;
    while (block_size < BLOCK_SIZE_MAX && length > length_max * (float)block_size) {
        block_size *= 2U;
    }

    const VkExtent2D size = visible.extent;
    const bool is_wide = size.width > size.height;
    VkRect2D blurred = {
        .extent = {(size.width + block_size - 1U) / block_size, (size.height + block_size - 1U) / block_size}};
    blurred.offset = is_wide ? (VkOffset2D){.y = (int32_t)size.height} : (VkOffset2D){.x = (int32_t)size.width};
    const emp_draw_pool_texture_t *copy =
        emp_draw_take_texture(&users[0], size.width + (is_wide ? 0U : blurred.extent.width),
                              size.height + (is_wide ? blurred.extent.height : 0U));
    const emp_draw_pool_texture_t *rows =
        emp_draw_take_texture(&users[1], blurred.extent.width, blurred.extent.height);

    const emp_draw_surface_t surface = frame->surface;
    emp_draw_pass_end(frame);
    const bool has_copy = copy != NULL && rows != NULL &&
                          emp_gpu_copy(&frame->gpu, surface.texture, visible, copy->texture) == EMP_OK;
    if (has_copy) {
        blur_copy(frame, copy, size, rows, &blurred, (float)block_size, length);
    }
    emp_draw_pass_begin(frame, &surface, false);
    if (has_copy) {
        draw_mix(frame, copy, &visible, &blurred, (float)block_size, blur, area);
    }
    emp_draw_return_texture(&users[0]);
    emp_draw_return_texture(&users[1]);
}
