/* Lines, arcs and triangles */

#include "draw_private.h"

#include "shaders/generated/line_frag.h"
#include "shaders/generated/line_vert.h"

#include <math.h>

/* The numbers in line.frag */
typedef enum kind { KIND_LINE, KIND_ARC, KIND_TRIANGLE } kind_t;

/* The input of line.vert. All lengths are pixels. */
typedef struct shape {
    float area[4];      /* x, y, width and height of the pixels that the shape can change */
    float values[3][4]; /* first, second and third of line.frag, which describes them */
    emp_draw_color_t color;
    uint32_t kind;
} shape_t;

typedef struct point {
    float x;
    float y;
} point_t;

static const VkVertexInputAttributeDescription attributes[] = {
    {.location = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, area)},
    {.location = 1, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, values)},
    {.location = 2, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, values) + sizeof(float[4])},
    {.location = 3, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(shape_t, values) + sizeof(float[8])},
    {.location = 4, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(shape_t, color.start)},
    {.location = 5, .format = VK_FORMAT_R8G8B8A8_UNORM, .offset = offsetof(shape_t, color.end)},
    {.location = 6, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(shape_t, color.gradient)},
    {.location = 7, .format = VK_FORMAT_R32_UINT, .offset = offsetof(shape_t, kind)},
};

static emp_gpu_pipeline_t *pipeline;

emp_result_t emp_draw_lines_start(void)
{
    return emp_gpu_pipeline_create(
        &(emp_gpu_pipeline_desc_t){
            .vertex = {line_vert, sizeof(line_vert)},
            .fragment = {line_frag, sizeof(line_frag)},
            .instance_size = sizeof(shape_t),
            .attributes = attributes,
            .attribute_count = sizeof(attributes) / sizeof(attributes[0]),
            .push_constant_size = EMP_DRAW_PUSH_CONSTANTS_SIZE,
            .blend = EMP_GPU_BLEND_ALPHA,
            .target_format = EMP_GPU_TARGET_FORMAT,
        },
        &pipeline);
}

void emp_draw_lines_stop(void)
{
    emp_gpu_pipeline_destroy(pipeline);
    pipeline = NULL;
}

/* LVGL has integers or floats for a point. The result is a position in the image that the pass draws into. */
static point_t point_in_image(const emp_draw_frame_t *frame, const lv_point_precise_t *point)
{
    return (point_t){(float)point->x - (float)frame->surface.origin.x, (float)point->y - (float)frame->surface.origin.y};
}

static void add_shape(emp_draw_frame_t *frame, shape_t *shape, const lv_area_t *bounds, const lv_area_t *clip)
{
    if (emp_draw_visible(bounds, clip, shape->area)) {
        emp_draw_add(frame, pipeline, NULL, shape, sizeof(*shape));
    }
}

/* Returns the smallest area that contains the points and the margin around them. */
static lv_area_t area_around(const point_t *points, size_t count, float margin)
{
    point_t first = points[0];
    point_t last = points[0];
    for (size_t i = 1; i < count; i++) {
        first.x = fminf(first.x, points[i].x);
        first.y = fminf(first.y, points[i].y);
        last.x = fmaxf(last.x, points[i].x);
        last.y = fmaxf(last.y, points[i].y);
    }
    return (lv_area_t){
        .x1 = (int32_t)floorf(first.x - margin),
        .y1 = (int32_t)floorf(first.y - margin),
        .x2 = (int32_t)ceilf(last.x + margin) - 1,
        .y2 = (int32_t)ceilf(last.y + margin) - 1,
    };
}

/* --- Lines --- */

/* LVGL draws dashes only in horizontal and vertical lines. The dashes have a fixed position on the display, thus a line
 * that moves does not move its dashes. */
static void write_dashes(shape_t *shape, const lv_draw_line_dsc_t *line, int32_t origin)
{
    if (line->dash_width > 0 && line->dash_gap > 0) {
        const int32_t period = line->dash_width + line->dash_gap;
        shape->values[1][1] = (float)line->dash_width;
        shape->values[1][2] = (float)period;
        shape->values[1][3] = (float)(origin % period);
    }
}

/* A point of LVGL is a pixel. The center of a line with an odd width goes through the center of the pixel, and the center
 * of a line with an even width goes through its top left corner. But the square end of a horizontal or vertical line is
 * always at the edge of the pixel. */
static void add_line(emp_draw_frame_t *frame, const lv_draw_line_dsc_t *line, const lv_point_precise_t *start,
                     const lv_point_precise_t *end, const lv_area_t *clip)
{
    point_t points[] = {point_in_image(frame, start), point_in_image(frame, end)};
    const bool is_horizontal = points[0].y == points[1].y;
    const bool is_vertical = points[0].x == points[1].x;
    if (is_horizontal && is_vertical) {
        return; /* LVGL draws no line without a length, also if it has round ends. */
    }
    const bool is_round[] = {line->round_start != 0U, line->round_end != 0U};
    shape_t shape = {.kind = KIND_LINE, .color = emp_draw_plain_color(line->color, line->opa)};
    const float middle = line->width % 2 != 0 ? 0.5f : 0.0f;
    for (size_t i = 0; i < 2; i++) {
        points[i].x += is_horizontal && !is_round[i] ? 0.0f : middle;
        points[i].y += is_vertical && !is_round[i] ? 0.0f : middle;
        shape.values[0][2 * i] = points[i].x;
        shape.values[0][2 * i + 1] = points[i].y;
        shape.values[2][i] = is_round[i] ? 1.0f : 0.0f;
    }
    const float half_width = (float)line->width * 0.5f;
    shape.values[1][0] = half_width;
    if (is_horizontal || is_vertical) {
        write_dashes(&shape, line, is_horizontal ? frame->surface.origin.x : frame->surface.origin.y);
    }
    const lv_area_t bounds = area_around(points, 2, half_width + 1.0f);
    add_shape(frame, &shape, &bounds, clip);
}

static bool is_gap(const lv_point_precise_t *point)
{
    return point->x == LV_DRAW_LINE_POINT_NONE || point->y == LV_DRAW_LINE_POINT_NONE;
}

bool emp_draw_line(emp_draw_frame_t *frame, const lv_draw_line_dsc_t *line, const lv_area_t *clip)
{
    if (line->width <= 0) {
        return true;
    }
    if (line->points == NULL) {
        add_line(frame, line, &line->p1, &line->p2, clip);
        return true;
    }
    for (int32_t i = 1; i < line->point_cnt; i++) {
        if (!is_gap(&line->points[i - 1]) && !is_gap(&line->points[i])) {
            add_line(frame, line, &line->points[i - 1], &line->points[i], clip);
        }
    }
    return true;
}

/* --- Arcs --- */

bool emp_draw_arc(emp_draw_frame_t *frame, const lv_draw_arc_dsc_t *arc, const lv_area_t *area, const lv_area_t *clip)
{
    static const float full_turn = 360.0f; /* degrees */
    static const float radians = 0.01745329252f;
    if (arc->img_src != NULL) {
        return false;
    }
    const float start = (float)arc->start_angle;
    const float end = (float)arc->end_angle;
    if (start == end || arc->width <= 0) {
        return true;
    }
    float angle = fmodf(end - start, full_turn);
    angle += angle < 0.0f ? full_turn : 0.0f;

    const float radius = (float)arc->radius;
    shape_t shape = {
        .values = {{(float)(arc->center.x - frame->surface.origin.x), (float)(arc->center.y - frame->surface.origin.y),
                    radius, LV_MAX(radius - (float)arc->width, 0.0f)},
                   {cosf(start * radians), sinf(start * radians), cosf(end * radians), sinf(end * radians)},
                   {angle == 0.0f ? 1.0f : 0.0f, angle > full_turn * 0.5f ? 1.0f : 0.0f, arc->rounded ? 1.0f : 0.0f}},
        .kind = KIND_ARC,
        .color = emp_draw_plain_color(arc->color, arc->opa),
    };
    add_shape(frame, &shape, area, clip);
    return true;
}

/* --- Triangles --- */

bool emp_draw_triangle(emp_draw_frame_t *frame, const lv_draw_triangle_dsc_t *triangle, const lv_area_t *clip)
{
    point_t points[3];
    for (size_t i = 0; i < 3; i++) {
        points[i] = point_in_image(frame, &triangle->p[i]);
    }
    /* line.frag needs the corners in clockwise order. */
    const float turn = (points[1].x - points[0].x) * (points[2].y - points[0].y) -
                       (points[1].y - points[0].y) * (points[2].x - points[0].x);
    if (turn == 0.0f) {
        return true; /* The corners are on one line. */
    }
    const size_t second = turn > 0.0f ? 1U : 2U;
    const size_t third = turn > 0.0f ? 2U : 1U;
    shape_t shape = {
        .values = {{points[0].x, points[0].y, points[second].x, points[second].y}, {points[third].x, points[third].y}},
        .kind = KIND_TRIANGLE,
        .color = emp_draw_plain_color(triangle->color, triangle->opa),
    };
    const lv_area_t bounds = area_around(points, 3, 0.0f);
    if (triangle->grad.dir != LV_GRAD_DIR_NONE &&
        !emp_draw_gradient(&triangle->grad, &bounds, triangle->opa, &shape.color)) {
        return false;
    }
    add_shape(frame, &shape, &bounds, clip);
    return true;
}
