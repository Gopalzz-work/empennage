/* Draws images. The pixels are in a texture. */

#include "draw_private.h"

#include "shaders/generated/image_frag.h"
#include "shaders/generated/image_vert.h"

#include <math.h>

/* The numbers in image.frag */
enum {
    IS_TILED = 1,  /* The image repeats in both directions. */
    IS_TURNED = 2, /* The image has a rotation, thus its edges need the distance to the pixel. */
    IS_SMOOTH = 4  /* A pixel between two pixels of the image is a mix of them. */
};

/* The input of image.vert. All lengths are pixels. */
typedef struct item {
    float area[4]; /* x, y, width and height of the pixels that the image can change */
    /* The position in the image is {x * turn[0] + y * turn[1] + offset[0], x * turn[2] + y * turn[3] + offset[1]}. */
    float turn[4];
    float offset[2];
    float source[4];   /* x, y, width and height of the image in the texture */
    float clip_box[4]; /* the box with the round corners: its center and one half of its size */
    float clip_radius; /* 0: no round corners */
    float opacity;     /* from 0 to 1 */
    uint8_t color[4];  /* the new color, and the strength of the change */
    uint32_t flags;
} item_t;

static const VkVertexInputAttributeDescription attributes[] = {
    {.location = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(item_t, area)},
    {.location = 1, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(item_t, turn)},
    {.location = 2, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(item_t, offset)},
    {.location = 3, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(item_t, source)},
    {.location = 4, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(item_t, clip_box)},
    {.location = 5, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(item_t, clip_radius)},
    {.location = 6, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(item_t, color)},
    {.location = 7, .format = VK_FORMAT_R32_UINT, .offset = offsetof(item_t, flags)},
};

static emp_gpu_pipeline_t *pipeline;

emp_result_t emp_draw_images_start(void)
{
    return emp_gpu_pipeline_create(
        &(emp_gpu_pipeline_desc_t){
            .vertex = {image_vert, sizeof(image_vert)},
            .fragment = {image_frag, sizeof(image_frag)},
            .instance_size = sizeof(item_t),
            .attributes = attributes,
            .attribute_count = sizeof(attributes) / sizeof(attributes[0]),
            .push_constant_size = EMP_DRAW_PUSH_CONSTANTS_SIZE,
            .blend = EMP_GPU_BLEND_ALPHA,
            .target_format = EMP_GPU_TARGET_FORMAT,
        },
        &pipeline);
}

void emp_draw_images_stop(void)
{
    emp_draw_image_store_stop();
    emp_gpu_pipeline_destroy(pipeline);
    pipeline = NULL;
}

/* Returns the area of the changed image, as LVGL calculates it. LVGL refreshes only this area if the image changes. */
static lv_area_t transformed_area(const lv_draw_image_dsc_t *image, const lv_area_t *area)
{
    const int32_t right = lv_area_get_width(area) - 1;
    const int32_t bottom = lv_area_get_height(area) - 1;
    lv_point_t corners[] = {{0, 0}, {right, 0}, {0, bottom}, {right, bottom}};
    lv_area_t result = {.x1 = INT32_MAX, .y1 = INT32_MAX, .x2 = INT32_MIN, .y2 = INT32_MIN};
    for (size_t i = 0; i < sizeof(corners) / sizeof(corners[0]); i++) {
        lv_point_transform(&corners[i], image->rotation, image->scale_x, image->scale_y, &image->pivot, true);
        result.x1 = LV_MIN(result.x1, corners[i].x);
        result.y1 = LV_MIN(result.y1, corners[i].y);
        result.x2 = LV_MAX(result.x2, corners[i].x);
        result.y2 = LV_MAX(result.y2, corners[i].y);
    }
    lv_area_move(&result, area->x1, area->y1);
    return result;
}

/* LVGL turns and scales the centers of the pixels around the center of the pivot pixel. */
static void write_transform(item_t *item, const lv_draw_image_dsc_t *image, const lv_area_t *area)
{
    static const float radians = 0.001745329252f; /* for 0.1 degrees */
    const float sine = sinf((float)image->rotation * radians);
    const float cosine = cosf((float)image->rotation * radians);
    const float x_step = (float)LV_SCALE_NONE / (float)image->scale_x;
    const float y_step = (float)LV_SCALE_NONE / (float)image->scale_y;
    item->turn[0] = cosine * x_step;
    item->turn[1] = sine * x_step;
    item->turn[2] = -sine * y_step;
    item->turn[3] = cosine * y_step;

    const float x_pivot = (float)image->pivot.x + 0.5f;
    const float y_pivot = (float)image->pivot.y + 0.5f;
    const float x_center = (float)area->x1 + x_pivot;
    const float y_center = (float)area->y1 + y_pivot;
    item->offset[0] = x_pivot - x_center * item->turn[0] - y_center * item->turn[1];
    item->offset[1] = y_pivot - x_center * item->turn[2] - y_center * item->turn[3];
    item->flags |= image->rotation != 0 ? IS_TURNED : 0U;
    item->flags |= image->antialias != 0U ? IS_SMOOTH : 0U;
}

/* The descriptor has the area on the display. */
static void write_round_corners(item_t *item, const emp_draw_frame_t *frame, const lv_draw_image_dsc_t *image)
{
    const float width = (float)lv_area_get_width(&image->image_area);
    const float height = (float)lv_area_get_height(&image->image_area);
    item->clip_box[0] = (float)(image->image_area.x1 - frame->surface.origin.x) + width * 0.5f;
    item->clip_box[1] = (float)(image->image_area.y1 - frame->surface.origin.y) + height * 0.5f;
    item->clip_box[2] = width * 0.5f;
    item->clip_box[3] = height * 0.5f;
    item->clip_radius = LV_MIN((float)image->clip_radius, LV_MIN(width, height) * 0.5f);
}

static bool is_supported(const lv_draw_image_dsc_t *image)
{
    return image->blend_mode == LV_BLEND_MODE_NORMAL && image->skew_x == 0 && image->skew_y == 0 &&
           image->colorkey == NULL && image->bitmap_mask_src == NULL;
}

bool emp_draw_pixels(emp_draw_frame_t *frame, const emp_draw_pixels_t *pixels, const lv_draw_image_dsc_t *image,
                     const lv_area_t *area, const lv_area_t *clip)
{
    if (!is_supported(image)) {
        return false;
    }
    item_t item = {
        .turn = {1.0f, 0.0f, 0.0f, 1.0f},
        .offset = {-(float)area->x1, -(float)area->y1},
        .source = {(float)pixels->x, (float)pixels->y, (float)pixels->width, (float)pixels->height},
        .opacity = (float)emp_draw_opacity(image->opa) / 255.0f,
        .color = {image->recolor.red, image->recolor.green, image->recolor.blue,
                  pixels->has_color ? emp_draw_opacity(image->recolor_opa) : 255U},
    };
    lv_area_t bounds = *area;
    const bool is_transformed =
        image->rotation != 0 || image->scale_x != LV_SCALE_NONE || image->scale_y != LV_SCALE_NONE;
    if (image->tile) {
        item.offset[0] = (float)(frame->surface.origin.x - image->image_area.x1);
        item.offset[1] = (float)(frame->surface.origin.y - image->image_area.y1);
        item.flags = IS_TILED;
    } else if (is_transformed) {
        write_transform(&item, image, area);
        bounds = transformed_area(image, area);
    }
    /* LVGL draws no round corners for an image with a rotation or a scale. */
    if (image->clip_radius > 0 && !is_transformed) {
        write_round_corners(&item, frame, image);
    }
    if (emp_draw_visible(&bounds, clip, item.area)) {
        emp_draw_add(frame, pipeline, pixels->texture, &item, sizeof(item));
    }
    return true;
}

/* An app can change the pixels of a canvas and of a draw buffer without a message to LVGL. */
static bool can_change(const lv_draw_image_dsc_t *image)
{
#if LV_USE_CANVAS
    if (image->base.obj != NULL && lv_obj_check_type(image->base.obj, &lv_canvas_class)) {
        return true;
    }
#endif
    return lv_image_src_get_type(image->src) == LV_IMAGE_SRC_VARIABLE &&
           (((const lv_image_dsc_t *)image->src)->header.flags & LV_IMAGE_FLAGS_MODIFIABLE) != 0U;
}

bool emp_draw_image(emp_draw_frame_t *frame, const lv_draw_image_dsc_t *image, const lv_area_t *area,
                    const lv_area_t *clip)
{
    if (!is_supported(image)) {
        return false;
    }
    const emp_draw_pixels_t *pixels = emp_draw_find_image(frame, image->src, can_change(image));
    return pixels != NULL && emp_draw_pixels(frame, pixels, image, area, clip);
}
