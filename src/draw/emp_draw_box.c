/* Boxes. The renderer collects boxes and draws them with one command. */

#include "draw_private.h"

#include "shaders/generated/box_frag.h"
#include "shaders/generated/box_vert.h"

#include <emp_internal/log.h>

#include <string.h>

/* The input of box.vert */
typedef struct box {
    float x;
    float y;
    float width;
    float height;
    uint8_t color[4]; /* red, green, blue and alpha. The color is not multiplied by its alpha. */
} box_t;

typedef struct push_constants {
    float pixel_width;
    float pixel_height;
} push_constants_t;

enum { BOXES_MAX = 256 }; /* The boxes of one draw command */

static const VkVertexInputAttributeDescription attributes[] = {
    {.location = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(box_t, x)},
    {.location = 1, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(box_t, color)},
};

static emp_gpu_pipeline_t *pipeline;
static PFN_vkCmdDraw draw_command;

/* The boxes of the active pass. Only one display draws at a time. */
static box_t boxes[BOXES_MAX];
static size_t box_count;

emp_result_t emp_draw_boxes_start(void)
{
    box_count = 0;
    draw_command = (PFN_vkCmdDraw)emp_gpu_function("vkCmdDraw");
    if (draw_command == NULL) {
        return EMP_ERROR_GPU;
    }
    return emp_gpu_pipeline_create(
        &(emp_gpu_pipeline_desc_t){
            .vertex = {box_vert, sizeof(box_vert)},
            .fragment = {box_frag, sizeof(box_frag)},
            .instance_size = sizeof(box_t),
            .attributes = attributes,
            .attribute_count = sizeof(attributes) / sizeof(attributes[0]),
            .push_constant_size = sizeof(push_constants_t),
            .blend = EMP_GPU_BLEND_ALPHA,
            .target_format = EMP_GPU_TARGET_FORMAT,
        },
        &pipeline);
}

void emp_draw_boxes_stop(void)
{
    emp_gpu_pipeline_destroy(pipeline);
    pipeline = NULL;
}

void emp_draw_boxes_flush(emp_draw_frame_t *frame)
{
    if (box_count == 0U) {
        return;
    }
    void *data = NULL;
    const size_t size = box_count * sizeof(boxes[0]);
    if (emp_gpu_instances(&frame->gpu, size, &data) == EMP_OK) {
        (void)memcpy(data, boxes, size);
        const push_constants_t constants = {2.0f / (float)frame->width, 2.0f / (float)frame->height};
        emp_gpu_bind(&frame->gpu, pipeline, NULL);
        emp_gpu_push(&frame->gpu, &constants, sizeof(constants));
        draw_command(frame->gpu.commands, 4, (uint32_t)box_count, 0, 0);
    } else {
        emp_log(EMP_LOG_ERROR, "A frame has too many boxes. The renderer does not draw the last %u.",
                (unsigned int)box_count);
    }
    box_count = 0;
}

void emp_draw_box(emp_draw_frame_t *frame, const lv_area_t *area, const lv_area_t *clip, lv_color_t color,
                  lv_opa_t opa)
{
    const lv_area_t visible = {
        .x1 = LV_MAX(area->x1, clip->x1),
        .y1 = LV_MAX(area->y1, clip->y1),
        .x2 = LV_MIN(area->x2, clip->x2),
        .y2 = LV_MIN(area->y2, clip->y2),
    };
    if (opa <= LV_OPA_MIN || visible.x1 > visible.x2 || visible.y1 > visible.y2) {
        return;
    }
    if (box_count == BOXES_MAX) {
        emp_draw_boxes_flush(frame);
    }
    boxes[box_count] = (box_t){
        .x = (float)visible.x1,
        .y = (float)visible.y1,
        .width = (float)lv_area_get_width(&visible),
        .height = (float)lv_area_get_height(&visible),
        /* The software renderer of LVGL uses the same two limits for the opacity. */
        .color = {color.red, color.green, color.blue, opa >= LV_OPA_MAX ? (uint8_t)LV_OPA_COVER : opa},
    };
    box_count++;
}
