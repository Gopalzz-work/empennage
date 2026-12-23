/* Boxes, borders, shadows and rounded masks */

#include "draw_private.h"

#include "shaders/generated/box_frag.h"
#include "shaders/generated/box_vert.h"
#include "shaders/generated/mask_frag.h"

/* The input of box.vert: a rounded box minus a rounded hole. All lengths are display pixels. */
typedef struct shape {
    float area[4]; /* x, y, width and height of the pixels that the shape can change */
    float box[4];  /* the center and one half of the size */
    float hole[4]; /* the same. A negative size is no hole. */
    float box_radius;
    float hole_radius;
    float blur; /* the distance from the edge of the box to the end of its shadow. 0: a sharp edge */
    emp_draw_color_t color;
} shape_t;

/* The edges of a box. right and bottom are the first pixels after the box, not its last pixels as in lv_area_t. */
typedef struct edges {
    float left;
    float top;
    float right;
    float bottom;
} edges_t;

enum { SHADOW_WIDTH_MIN = 4 }; /* pixels. The software renderer of LVGL draws a smaller shadow without a blur. */

static const VkVertexInputAttributeDescription attributes[] = {
    {.location = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, area)},
    {.location = 1, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, box)},
    {.location = 2, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, hole)},
    {.location = 3, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(shape_t, box_radius)},
    {.location = 4, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(shape_t, color.start)},
    {.location = 5, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(shape_t, color.end)},
    {.location = 6, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(shape_t, color.gradient)},
};

static emp_gpu_pipeline_t *box_pipeline;
static emp_gpu_pipeline_t *mask_pipeline;

emp_result_t emp_draw_boxes_start(void)
{
    emp_gpu_pipeline_desc_t desc = {
        .vertex = {box_vert, sizeof(box_vert)},
        .fragment = {box_frag, sizeof(box_frag)},
        .instance_size = sizeof(shape_t),
        .attributes = attributes,
        .attribute_count = sizeof(attributes) / sizeof(attributes[0]),
        .push_constant_size = EMP_DRAW_PUSH_CONSTANTS_SIZE,
        .blend = EMP_GPU_BLEND_ALPHA,
        .target_format = EMP_GPU_TARGET_FORMAT,
    };
    const emp_result_t result = emp_gpu_pipeline_create(&desc, &box_pipeline);
    if (result != EMP_OK) {
        return result;
    }
    desc.fragment = (emp_gpu_shader_t){mask_frag, sizeof(mask_frag)};
    desc.blend = EMP_GPU_BLEND_MASK;
    return emp_gpu_pipeline_create(&desc, &mask_pipeline);
}

void emp_draw_boxes_stop(void)
{
    emp_gpu_pipeline_destroy(mask_pipeline);
    emp_gpu_pipeline_destroy(box_pipeline);
    mask_pipeline = NULL;
    box_pipeline = NULL;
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

/* A shape without a hole and with one color */
static shape_t make_shape(const edges_t *edges, int32_t radius, lv_color_t color, lv_opa_t opa)
{
    shape_t shape = {
        .hole = {0.0f, 0.0f, -1.0f, -1.0f},
        .box_radius = radius_of(edges, radius),
        .color = emp_draw_plain_color(color, opa),
    };
    write_box(shape.box, edges);
    return shape;
}

/* Draws the shape. It changes only the pixels that are in bounds and in clip. */
static void add_shape(emp_draw_frame_t *frame, const emp_gpu_pipeline_t *pipeline, shape_t *shape,
                      const lv_area_t *bounds, const lv_area_t *clip)
{
    if (emp_draw_visible(bounds, clip, shape->area)) {
        emp_draw_add(frame, pipeline, NULL, shape, sizeof(*shape));
    }
}

/* --- Shapes --- */

bool emp_draw_fill(emp_draw_frame_t *frame, const lv_draw_fill_dsc_t *fill, const lv_area_t *area,
                   const lv_area_t *clip)
{
    const edges_t edges = edges_of(area, 0.0f);
    shape_t shape = make_shape(&edges, fill->radius, fill->color, fill->opa);
    if (fill->grad.dir != LV_GRAD_DIR_NONE && !emp_draw_gradient(&fill->grad, area, fill->opa, &shape.color)) {
        return false;
    }
    add_shape(frame, box_pipeline, &shape, area, clip);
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
    add_shape(frame, box_pipeline, &shape, area, clip);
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
    add_shape(frame, box_pipeline, &shape, &bounds, clip);
    return true;
}

bool emp_draw_mask(emp_draw_frame_t *frame, const lv_draw_mask_rect_dsc_t *mask, const lv_area_t *area,
                   const lv_area_t *clip)
{
    lv_area_t box = mask->area;
    lv_area_move(&box, -frame->surface.origin.x, -frame->surface.origin.y);
    const edges_t edges = edges_of(&box, 0.0f);
    shape_t shape = make_shape(&edges, mask->radius, lv_color_black(), LV_OPA_COVER);
    add_shape(frame, mask_pipeline, &shape, mask->keep_outside != 0U ? &box : area, clip);
    return true;
}
