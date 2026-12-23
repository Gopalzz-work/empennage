/* Text: one item for each glyph */

#include "glyph_texture.h"

#include "shaders/generated/glyph_frag.h"
#include "shaders/generated/glyph_subpixel_frag.h"
#include "shaders/generated/glyph_vert.h"

#include <emp_internal/log.h>

#include <math.h>

/* The input of glyph.vert. No display and no glyph texture has more than 32767 pixels in one direction. */
typedef struct glyph_item {
    int16_t area[4];    /* x, y, width and height of the pixels that the glyph can change */
    uint16_t image[4];  /* x and y in the glyph texture, width and height in pixels */
    float direction[2]; /* the cosine and the sine of the rotation */
    float offset[2];    /* from the turned position of a pixel to its position in the image */
    uint8_t color[4];   /* red, green, blue and alpha. The color is not multiplied by its alpha. */
} glyph_item_t;

enum {
    FULL_ROTATION = 3600, /* LVGL uses 0.1 degrees. */
    COORDINATE_MAX = 32767,
    SUBPIXEL_WIDTH_MAX = EMP_GLYPH_PAGE_SIZE / 3 /* pixels. The three values of each pixel fill a normal page. */
};

static const VkVertexInputAttributeDescription attributes[] = {
    {.location = 0, .format = VK_FORMAT_R16G16B16A16_SINT, .offset = offsetof(glyph_item_t, area)},
    {.location = 1, .format = VK_FORMAT_R16G16B16A16_UINT, .offset = offsetof(glyph_item_t, image)},
    {.location = 2, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(glyph_item_t, direction)},
    {.location = 3, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(glyph_item_t, offset)},
    {.location = 4, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(glyph_item_t, color)},
};

static emp_gpu_pipeline_t *grayscale_pipeline;
static emp_gpu_pipeline_t *subpixel_pipeline; /* NULL: the GPU has no dual-source blending. */
static bool image_failed; /* A glyph of the active frame has no image. */

static emp_result_t create_pipeline(emp_gpu_shader_t fragment, emp_gpu_blend_t blend, emp_gpu_pipeline_t **pipeline)
{
    return emp_gpu_pipeline_create(
        &(emp_gpu_pipeline_desc_t){
            .vertex = {glyph_vert, sizeof(glyph_vert)},
            .fragment = fragment,
            .instance_size = sizeof(glyph_item_t),
            .attributes = attributes,
            .attribute_count = sizeof(attributes) / sizeof(attributes[0]),
            .push_constant_size = sizeof(float[2]),
            .blend = blend,
            .target_format = EMP_GPU_TARGET_FORMAT,
        },
        pipeline);
}

emp_result_t emp_draw_text_start(void)
{
    image_failed = false;
    emp_result_t result = emp_glyph_texture_start();
    if (result == EMP_OK) {
        result = create_pipeline((emp_gpu_shader_t){glyph_frag, sizeof(glyph_frag)}, EMP_GPU_BLEND_ALPHA,
                                 &grayscale_pipeline);
    }
    if (result == EMP_OK && emp_gpu_device()->dual_source_blending) {
        result = create_pipeline((emp_gpu_shader_t){glyph_subpixel_frag, sizeof(glyph_subpixel_frag)},
                                 EMP_GPU_BLEND_DUAL_SOURCE, &subpixel_pipeline);
    }
    return result;
}

void emp_draw_text_stop(void)
{
    emp_gpu_pipeline_destroy(subpixel_pipeline);
    subpixel_pipeline = NULL;
    emp_gpu_pipeline_destroy(grayscale_pipeline);
    grayscale_pipeline = NULL;
    emp_glyph_texture_stop();
}

void emp_draw_text_end(void)
{
    if (image_failed) {
        emp_log(EMP_LOG_ERROR, "The renderer cannot make the images of some glyphs. The text is not complete.");
        image_failed = false;
    }
    emp_glyph_texture_end_frame();
}

/* --- Pixel order --- */

static emp_glyph_format_t get_format(emp_subpixel_t order)
{
    switch (order) {
    case EMP_SUBPIXEL_RGB:
        return EMP_GLYPH_SUBPIXEL_RGB;
    case EMP_SUBPIXEL_BGR:
        return EMP_GLYPH_SUBPIXEL_BGR;
    default:
        return EMP_GLYPH_GRAYSCALE;
    }
}

void emp_draw_text_forget_order(emp_subpixel_t order)
{
    const emp_glyph_format_t format = get_format(order);
    if (format != EMP_GLYPH_GRAYSCALE) { /* Each display can need grayscale images. */
        emp_glyph_texture_remove_format(format);
    }
}

/* Subpixel text has one alpha for each color, but an image has only one alpha. Thus the image below the text must be
 * opaque, and this is only true for the image of the display. LVGL can also turn a layer and change its size, and then the
 * three parts of a pixel are at the wrong position. */
static emp_glyph_format_t select_format(const emp_draw_frame_t *frame, const emp_draw_glyph_t *glyph)
{
    const bool is_display = frame->surface.texture == NULL;
    const bool is_turned = glyph->rotation % FULL_ROTATION != 0;
    return subpixel_pipeline != NULL && is_display && !is_turned ? get_format(frame->pixel_order) : EMP_GLYPH_GRAYSCALE;
}

/* --- Images --- */

static emp_glyph_key_t get_key(const emp_draw_frame_t *frame, const emp_draw_glyph_t *glyph)
{
    return (emp_glyph_key_t){
        .font = glyph->source->resolved_font,
        .glyph = glyph->source->gid.index,
        .format = select_format(frame, glyph),
    };
}

/* Gets the image from the text module. It is grayscale if a subpixel image does not fit into a normal page. Text of this
 * size has smooth edges without subpixels. */
static emp_result_t get_image(const emp_glyph_key_t *key, emp_glyph_image_t *image)
{
    const emp_result_t result = emp_text_glyph_image(key->font, key->glyph, key->format, image);
    if (result == EMP_OK && image->is_subpixel && image->width > (uint32_t)SUBPIXEL_WIDTH_MAX) {
        return emp_text_glyph_image(key->font, key->glyph, EMP_GLYPH_GRAYSCALE, image);
    }
    return result;
}

void emp_draw_make_glyph(emp_draw_frame_t *frame, const emp_draw_glyph_t *glyph)
{
    const emp_glyph_key_t key = get_key(frame, glyph);
    if (emp_glyph_texture_find(&key) != NULL) {
        return;
    }
    emp_glyph_image_t image = {0};
    bool is_permanent = true;
    if (get_image(&key, &image) != EMP_OK) {
        /* The text module did not make this font, thus the image is always grayscale. For example, the symbols of LVGL are
         * in a font of LVGL. LVGL sets static_bitmap for a font that is constant data of the program. */
        is_permanent = key.font->static_bitmap != 0U;
        if (!emp_draw_lvgl_glyph_image(glyph, &image)) {
            image_failed = true;
            return;
        }
    }
    if (emp_glyph_texture_add(frame, &key, &image, is_permanent) != EMP_OK) {
        image_failed = true;
    }
}

/* --- Drawing --- */

/* Writes the pixels that are in bounds and in clip. Returns false if there are none. */
static bool write_area(glyph_item_t *item, const lv_area_t *bounds, const lv_area_t *clip)
{
    const int32_t left = LV_MAX3(bounds->x1, clip->x1, 0);
    const int32_t top = LV_MAX3(bounds->y1, clip->y1, 0);
    const int32_t right = LV_MIN3(bounds->x2, clip->x2, COORDINATE_MAX - 1);
    const int32_t bottom = LV_MIN3(bounds->y2, clip->y2, COORDINATE_MAX - 1);
    if (left > right || top > bottom) {
        return false;
    }
    item->area[0] = (int16_t)left;
    item->area[1] = (int16_t)top;
    item->area[2] = (int16_t)(right - left + 1);
    item->area[3] = (int16_t)(bottom - top + 1);
    return true;
}

/* Turns the image around the center of the pixel at the pivot, clockwise. The software renderer of LVGL does the same.
 * Returns the area of the turned image. */
static lv_area_t write_rotation(glyph_item_t *item, const lv_area_t *box, const lv_point_t *pivot, int32_t rotation)
{
    const float angle = (float)rotation * (6.28318531f / (float)FULL_ROTATION);
    const float cosine = cosf(angle);
    const float sine = sinf(angle);
    const float pivot_x = (float)pivot->x + 0.5f;
    const float pivot_y = (float)pivot->y + 0.5f;
    const float left = (float)box->x1;
    const float top = (float)box->y1;
    item->direction[0] = cosine;
    item->direction[1] = sine;
    item->offset[0] = pivot_x - left - (pivot_x * cosine + pivot_y * sine);
    item->offset[1] = pivot_y - top - (pivot_y * cosine - pivot_x * sine);

    const float half_width = (float)lv_area_get_width(box) * 0.5f;
    const float half_height = (float)lv_area_get_height(box) * 0.5f;
    const float x = left + half_width - pivot_x; /* from the pivot to the center of the image */
    const float y = top + half_height - pivot_y;
    const float center_x = pivot_x + x * cosine - y * sine;
    const float center_y = pivot_y + x * sine + y * cosine;
    const float reach_x = fabsf(cosine) * half_width + fabsf(sine) * half_height + 1.0f; /* 1: the smooth edge */
    const float reach_y = fabsf(sine) * half_width + fabsf(cosine) * half_height + 1.0f;
    return (lv_area_t){
        .x1 = (int32_t)floorf(center_x - reach_x),
        .y1 = (int32_t)floorf(center_y - reach_y),
        .x2 = (int32_t)ceilf(center_x + reach_x),
        .y2 = (int32_t)ceilf(center_y + reach_y),
    };
}

bool emp_draw_glyph(emp_draw_frame_t *frame, const emp_draw_glyph_t *glyph, const lv_area_t *clip)
{
    const emp_glyph_key_t key = get_key(frame, glyph);
    const emp_texture_glyph_t *image = emp_glyph_texture_find(&key);
    if (image == NULL) {
        return false;
    }
    const int32_t left = glyph->pen.x + image->left;
    const int32_t top = glyph->pen.y - image->top;
    const lv_area_t box = {left, top, left + (int32_t)image->width - 1, top + (int32_t)image->height - 1};
    glyph_item_t item = {
        .image = {(uint16_t)image->x, (uint16_t)image->y, (uint16_t)image->width, (uint16_t)image->height},
        .direction = {1.0f, 0.0f},
        .offset = {(float)-left, (float)-top},
        /* The software renderer of LVGL uses the same limit for the opacity. */
        .color = {glyph->color.red, glyph->color.green, glyph->color.blue,
                  glyph->opa >= LV_OPA_MAX ? (uint8_t)LV_OPA_COVER : glyph->opa},
    };
    const int32_t rotation = glyph->rotation % FULL_ROTATION;
    const lv_area_t bounds = rotation != 0 ? write_rotation(&item, &box, &glyph->pivot, rotation) : box;
    if (write_area(&item, &bounds, clip)) {
        emp_draw_add(frame, image->is_subpixel ? subpixel_pipeline : grayscale_pipeline, image->texture, &item,
                     sizeof(item));
    }
    return true;
}
