/* Boxes, borders and shadows. The renderer collects them and draws them with one command. */

#include "draw_private.h"

#include "shaders/generated/box_frag.h"
#include "shaders/generated/box_vert.h"

#include <emp_internal/log.h>

#include <string.h>

/* The input of box.vert: a rounded box minus a rounded hole. All lengths are display pixels. */
typedef struct shape {
    float area[4]; /* x, y, width and height of the pixels that the shape can change */
    float box[4];  /* the center and one half of the size */
    float hole[4]; /* the same. A negative size is no hole. */
    float box_radius;
    float hole_radius;
    float blur; /* the distance from the edge of the box to the end of its shadow. 0: a sharp edge */
    uint8_t start_color[4]; /* red, green, blue and alpha. The color is not multiplied by its alpha. */
    uint8_t end_color[4];
    float gradient[3]; /* The position in the gradient is x * [0] + y * [1] + [2]. */
} shape_t;

/* The edges of a box. right and bottom are the first pixels after the box, not its last pixels as in lv_area_t. */
typedef struct edges {
    float left;
    float top;
    float right;
    float bottom;
} edges_t;

typedef struct push_constants {
    float pixel_width;
    float pixel_height;
} push_constants_t;

enum {
    SHAPES_MAX = 256,    /* The shapes of one draw command */
    SHADOW_WIDTH_MIN = 4 /* pixels. The software renderer of LVGL draws a smaller shadow without a blur. */
};

static const VkVertexInputAttributeDescription attributes[] = {
    {.location = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, area)},
    {.location = 1, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, box)},
    {.location = 2, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, hole)},
    {.location = 3, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(shape_t, box_radius)},
    {.location = 4, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(shape_t, start_color)},
    {.location = 5, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(shape_t, end_color)},
    {.location = 6, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(shape_t, gradient)},
};

static emp_gpu_pipeline_t *pipeline;
static PFN_vkCmdDraw draw_command;

/* The shapes of the active pass. Only one display draws at a time. */
static shape_t shapes[SHAPES_MAX];
static size_t shape_count;
static size_t lost_count; /* the shapes of the active frame that the renderer cannot draw */

emp_result_t emp_draw_boxes_start(void)
{
    shape_count = 0;
    lost_count = 0;
    draw_command = (PFN_vkCmdDraw)emp_gpu_function("vkCmdDraw");
    if (draw_command == NULL) {
        return EMP_ERROR_GPU;
    }
    return emp_gpu_pipeline_create(
        &(emp_gpu_pipeline_desc_t){
            .vertex = {box_vert, sizeof(box_vert)},
            .fragment = {box_frag, sizeof(box_frag)},
            .instance_size = sizeof(shape_t),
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
    if (shape_count == 0U) {
        return;
    }
    void *data = NULL;
    const size_t size = shape_count * sizeof(shapes[0]);
    if (emp_gpu_instances(&frame->gpu, size, &data) == EMP_OK) {
        (void)memcpy(data, shapes, size);
        const push_constants_t constants = {2.0f / (float)frame->width, 2.0f / (float)frame->height};
        emp_gpu_bind(&frame->gpu, pipeline, NULL);
        emp_gpu_push(&frame->gpu, &constants, sizeof(constants));
        draw_command(frame->gpu.commands, 4, (uint32_t)shape_count, 0, 0);
    } else {
        lost_count += shape_count;
    }
    shape_count = 0;
}

void emp_draw_boxes_end(void)
{
    if (lost_count > 0U) {
        emp_log(EMP_LOG_ERROR, "A frame has too many boxes, borders and shadows. %u of them are not visible.",
                (unsigned int)lost_count);
        lost_count = 0;
    }
}

/* --- Values of a shape --- */

/* The amount makes the box larger on each side, or smaller if it is negative. */
static edges_t edges_of(const lv_area_t *area, float amount)
{
    return (edges_t){
        .left = (float)area->x1 - amount,
        .top = (float)area->y1 - amount,
        .right = (float)area->x2 + 1.0f + amount,
        .bottom = (float)area->y2 + 1.0f + amount,
    };
}

/* A radius cannot be larger than one half of the short side. LV_RADIUS_CIRCLE is a very large radius. */
static float radius_of(const edges_t *edges, int32_t radius)
{
    const float short_side = LV_MIN(edges->right - edges->left, edges->bottom - edges->top);
    const float limited = LV_MIN((float)radius, short_side * 0.5f);
    return LV_MAX(limited, 0.0f);
}

static void write_box(float box[4], const edges_t *edges)
{
    box[0] = (edges->left + edges->right) * 0.5f;
    box[1] = (edges->top + edges->bottom) * 0.5f;
    box[2] = (edges->right - edges->left) * 0.5f;
    box[3] = (edges->bottom - edges->top) * 0.5f;
}

static void write_color(uint8_t bytes[4], lv_color_t color, uint32_t opa)
{
    bytes[0] = color.red;
    bytes[1] = color.green;
    bytes[2] = color.blue;
    /* The software renderer of LVGL uses the same limit for the opacity. */
    bytes[3] = opa >= LV_OPA_MAX ? (uint8_t)LV_OPA_COVER : (uint8_t)opa;
}

/* A shape without a hole and with one color */
static shape_t make_shape(const edges_t *edges, int32_t radius, lv_color_t color, lv_opa_t opa)
{
    shape_t shape = {.hole = {0.0f, 0.0f, -1.0f, -1.0f}, .box_radius = radius_of(edges, radius)};
    write_box(shape.box, edges);
    write_color(shape.start_color, color, opa);
    write_color(shape.end_color, color, opa);
    return shape;
}

/* Adds the shape to the batch. It changes only the pixels that are in bounds and in clip. */
static void add_shape(emp_draw_frame_t *frame, shape_t *shape, const lv_area_t *bounds, const lv_area_t *clip)
{
    const lv_area_t visible = {
        .x1 = LV_MAX(bounds->x1, clip->x1),
        .y1 = LV_MAX(bounds->y1, clip->y1),
        .x2 = LV_MIN(bounds->x2, clip->x2),
        .y2 = LV_MIN(bounds->y2, clip->y2),
    };
    if (visible.x1 > visible.x2 || visible.y1 > visible.y2) {
        return;
    }
    if (shape_count == SHAPES_MAX) {
        emp_draw_boxes_flush(frame);
    }
    shape->area[0] = (float)visible.x1;
    shape->area[1] = (float)visible.y1;
    shape->area[2] = (float)lv_area_get_width(&visible);
    shape->area[3] = (float)lv_area_get_height(&visible);
    shapes[shape_count] = *shape;
    shape_count++;
}

/* --- Shapes --- */

/* Returns the center of the pixel that gets the pure color. The software renderer of LVGL calculates it the same way.
 * position is a number from 0 to 255. */
static float stop_center(float origin, float size, uint8_t position)
{
    return origin + (float)((int32_t)size * position / 256) + 0.5f;
}

static void write_gradient(shape_t *shape, const lv_grad_dsc_t *gradient, const edges_t *edges, lv_opa_t opa)
{
    const lv_grad_stop_t *first = &gradient->stops[0];
    const lv_grad_stop_t *last = &gradient->stops[1];
    write_color(shape->start_color, first->color, LV_OPA_MIX2(first->opa, opa));
    write_color(shape->end_color, last->color, LV_OPA_MIX2(last->opa, opa));

    const bool is_horizontal = gradient->dir == LV_GRAD_DIR_HOR;
    const float origin = is_horizontal ? edges->left : edges->top;
    const float size = (is_horizontal ? edges->right : edges->bottom) - origin;
    const float start = stop_center(origin, size, first->frac);
    const float end = stop_center(origin, size, last->frac);
    /* Two colors at the same position make a sharp line. */
    const float slope = end > start ? 1.0f / (end - start) : 1.0f;
    shape->gradient[is_horizontal ? 0 : 1] = slope;
    shape->gradient[2] = -start * slope;
}

bool emp_draw_fill(emp_draw_frame_t *frame, const lv_draw_fill_dsc_t *fill, const lv_area_t *area,
                   const lv_area_t *clip)
{
    const lv_grad_dir_t direction = fill->grad.dir;
    const edges_t edges = edges_of(area, 0.0f);
    shape_t shape = make_shape(&edges, fill->radius, fill->color, fill->opa);
    if (direction != LV_GRAD_DIR_NONE) {
        if ((direction != LV_GRAD_DIR_HOR && direction != LV_GRAD_DIR_VER) || fill->grad.stops_count != 2U) {
            return false;
        }
        write_gradient(&shape, &fill->grad, &edges, fill->opa);
    }
    add_shape(frame, &shape, area, clip);
    return true;
}

/* The hole is the area inside the border. On a side without a border, the hole goes past the corners of the box. */
bool emp_draw_border(emp_draw_frame_t *frame, const lv_draw_border_dsc_t *border, const lv_area_t *area,
                     const lv_area_t *clip)
{
    const edges_t edges = edges_of(area, 0.0f);
    shape_t shape = make_shape(&edges, border->radius, border->color, border->opa);
    const float width = (float)border->width;
    const float outside = -(width + shape.box_radius);
    const unsigned int sides = (unsigned int)border->side;
    const edges_t hole = {
        .left = edges.left + ((sides & LV_BORDER_SIDE_LEFT) != 0U ? width : outside),
        .top = edges.top + ((sides & LV_BORDER_SIDE_TOP) != 0U ? width : outside),
        .right = edges.right - ((sides & LV_BORDER_SIDE_RIGHT) != 0U ? width : outside),
        .bottom = edges.bottom - ((sides & LV_BORDER_SIDE_BOTTOM) != 0U ? width : outside),
    };
    write_box(shape.hole, &hole);
    shape.hole_radius = LV_MAX(shape.box_radius - width, 0.0f);
    add_shape(frame, &shape, area, clip);
    return true;
}

/* The software renderer of LVGL blurs a shadow with two box filters. A filter with an even number of pixels has no pixel
 * in its center, and LVGL then moves the edge by one half of a pixel to the inside. The shadows of the two renderers must
 * have the same size, thus this function returns the same distance. */
static float shadow_inset(int32_t width)
{
    const int32_t first = width / 2;
    const int32_t second = width - first;
    return (first % 2 == 0 ? 0.5f : 0.0f) + (second % 2 == 0 ? 0.5f : 0.0f);
}

/* LVGL defines the width of a shadow as the blur at the two sides of the edge together, and it does not change the
 * radius for the spread. The hole is the area below the widget, minus one pixel at each side. Thus the smooth edge of the
 * widget has the shadow behind it, and a widget with a transparent background does not show the shadow. */
bool emp_draw_box_shadow(emp_draw_frame_t *frame, const lv_draw_box_shadow_dsc_t *shadow, const lv_area_t *area,
                         const lv_area_t *clip)
{
    lv_area_t core = *area;
    lv_area_increase(&core, shadow->spread, shadow->spread);
    lv_area_move(&core, shadow->ofs_x, shadow->ofs_y);
    const bool is_blurred = shadow->width >= SHADOW_WIDTH_MIN;
    const edges_t edges = edges_of(&core, is_blurred ? -shadow_inset(shadow->width) : 0.0f);
    if (edges.left >= edges.right || edges.top >= edges.bottom) {
        return true; /* A negative spread can remove the shadow. */
    }
    const edges_t hole = edges_of(area, -1.0f);
    shape_t shape = make_shape(&edges, shadow->radius, shadow->color, shadow->opa);
    shape.blur = is_blurred ? (float)shadow->width * 0.5f : 0.0f;
    shape.hole_radius = radius_of(&hole, shadow->radius);
    write_box(shape.hole, &hole);

    lv_area_t bounds = core;
    const int32_t blur_pixels = (shadow->width + 1) / 2;
    lv_area_increase(&bounds, blur_pixels, blur_pixels);
    add_shape(frame, &shape, &bounds, clip);
    return true;
}
