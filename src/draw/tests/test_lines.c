/* Lines, arcs and triangles. */

#include "draw_test.h"

#include <empennage/testkit.h>

enum { BLUE = 0x3B82F6, PINK = 0xEC4899, DARK = 0x27272A };

/* --- Lines --- */

typedef struct line {
    int32_t x1;
    int32_t y1;
    int32_t x2;
    int32_t y2;
    int32_t width;
    bool round_start;
    bool round_end;
    int32_t dash;
    int32_t gap;
    lv_opa_t opa;
} line_t;

static const line_t lines[] = {
    /* horizontal */
    {8, 10, 60, 10, 1, false, false, 0, 0, LV_OPA_COVER},
    {8, 20, 60, 20, 2, false, false, 0, 0, LV_OPA_COVER},
    {60, 32, 8, 32, 5, false, false, 0, 0, LV_OPA_COVER},
    {12, 46, 56, 46, 8, true, true, 0, 0, LV_OPA_COVER},
    {12, 60, 56, 60, 7, true, false, 0, 0, LV_OPA_COVER},
    {12, 74, 56, 74, 8, false, true, 0, 0, LV_OPA_50},
    {8, 88, 60, 88, 3, false, false, 6, 3, LV_OPA_COVER},
    {8, 98, 60, 98, 1, false, false, 1, 1, LV_OPA_COVER},
    /* vertical */
    {80, 8, 80, 60, 1, false, false, 0, 0, LV_OPA_COVER},
    {90, 60, 90, 8, 2, false, false, 0, 0, LV_OPA_COVER},
    {102, 8, 102, 60, 5, false, false, 0, 0, LV_OPA_COVER},
    {116, 12, 116, 56, 8, true, true, 0, 0, LV_OPA_50},
    {130, 12, 130, 56, 7, true, true, 0, 0, LV_OPA_COVER},
    {80, 70, 80, 122, 3, false, false, 6, 3, LV_OPA_COVER},
    /* diagonal */
    {150, 10, 210, 40, 1, false, false, 0, 0, LV_OPA_COVER},
    {150, 24, 210, 54, 4, false, false, 0, 0, LV_OPA_COVER},
    {150, 100, 210, 50, 9, true, true, 0, 0, LV_OPA_50},
    {230, 10, 236, 110, 5, false, false, 0, 0, LV_OPA_COVER},
    {290, 110, 250, 10, 12, false, true, 0, 0, LV_OPA_COVER},
    {100, 80, 130, 110, 14, false, false, 0, 0, LV_OPA_COVER},
};

static void draw_lines(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(BLUE);
    for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
        line.p1 = point_at(lines[i].x1, lines[i].y1);
        line.p2 = point_at(lines[i].x2, lines[i].y2);
        line.width = lines[i].width;
        line.round_start = lines[i].round_start;
        line.round_end = lines[i].round_end;
        line.dash_width = lines[i].dash;
        line.dash_gap = lines[i].gap;
        line.opa = lines[i].opa;
        lv_draw_line(layer, &line);
    }

    /* Several lines in one descriptor. The point in the middle makes a gap. */
    lv_point_precise_t points[] = {
        {10, 150}, {50, 130}, {90, 170}, {LV_DRAW_LINE_POINT_NONE, LV_DRAW_LINE_POINT_NONE}, {120, 150}, {200, 150}};
    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(PINK);
    line.width = 6;
    line.round_start = 1;
    line.round_end = 1;
    line.points = points;
    line.point_cnt = sizeof(points) / sizeof(points[0]);
    lv_draw_line(layer, &line);
}

/* --- Arcs --- */

typedef struct arc {
    uint16_t radius;
    int32_t width;
    int32_t start;
    int32_t end;
    bool rounded;
    lv_opa_t opa;
} arc_t;

static const arc_t arcs[] = {
    {28, 6, 0, 90, false, LV_OPA_COVER},     {28, 6, 0, 270, false, LV_OPA_COVER},
    {28, 6, 135, 45, true, LV_OPA_COVER},    {28, 7, 300, 60, true, LV_OPA_COVER},
    {28, 1, 0, 360, false, LV_OPA_COVER},    {28, 10, 20, 200, true, LV_OPA_50},
    {28, 28, 30, 120, false, LV_OPA_COVER},  {28, 40, 90, 330, false, LV_OPA_COVER},
    {27, 5, 180, 360, false, LV_OPA_COVER},  {28, 14, 350, 370, true, LV_OPA_COVER},
    {12, 3, 45, 315, true, LV_OPA_COVER},    {28, 28, 0, 360, false, LV_OPA_50},
};

static void draw_arcs(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    for (int32_t i = 0; i < (int32_t)(sizeof(arcs) / sizeof(arcs[0])); i++) {
        lv_draw_arc_dsc_t arc;
        lv_draw_arc_dsc_init(&arc);
        arc.color = lv_color_hex(BLUE);
        arc.center = (lv_point_t){36 + i % 4 * 72, 36 + i / 4 * 72};
        arc.radius = arcs[i].radius;
        arc.width = arcs[i].width;
        arc.start_angle = (lv_value_precise_t)arcs[i].start;
        arc.end_angle = (lv_value_precise_t)arcs[i].end;
        arc.rounded = arcs[i].rounded;
        arc.opa = arcs[i].opa;
        lv_draw_arc(layer, &arc);
    }
}

/* --- Triangles --- */

typedef struct triangle {
    int32_t points[6];
    lv_grad_dir_t direction;
    lv_opa_t opa;
} triangle_t;

static const triangle_t triangles[] = {
    {{8, 8, 58, 8, 58, 58}, LV_GRAD_DIR_NONE, LV_OPA_COVER},     {{80, 8, 80, 58, 130, 58}, LV_GRAD_DIR_NONE, LV_OPA_COVER},
    {{176, 8, 150, 58, 202, 58}, LV_GRAD_DIR_NONE, LV_OPA_50},   {{220, 20, 280, 34, 236, 60}, LV_GRAD_DIR_NONE, LV_OPA_COVER},
    {{8, 80, 58, 80, 33, 130}, LV_GRAD_DIR_VER, LV_OPA_COVER},   {{80, 130, 130, 130, 105, 80}, LV_GRAD_DIR_HOR, LV_OPA_COVER},
    {{202, 80, 150, 104, 180, 130}, LV_GRAD_DIR_VER, LV_OPA_70}, {{220, 100, 290, 104, 220, 108}, LV_GRAD_DIR_NONE, LV_OPA_COVER},
};

static void draw_triangles(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    for (size_t i = 0; i < sizeof(triangles) / sizeof(triangles[0]); i++) {
        lv_draw_triangle_dsc_t triangle;
        lv_draw_triangle_dsc_init(&triangle);
        for (size_t j = 0; j < 3; j++) {
            triangle.p[j] = point_at(triangles[i].points[2 * j], triangles[i].points[2 * j + 1]);
        }
        triangle.color = lv_color_hex(DARK);
        triangle.opa = triangles[i].opa;
        triangle.grad.dir = triangles[i].direction;
        triangle.grad.stops_count = 2;
        triangle.grad.stops[0] = (lv_grad_stop_t){.color = lv_color_hex(BLUE), .opa = LV_OPA_COVER, .frac = 0};
        triangle.grad.stops[1] = (lv_grad_stop_t){.color = lv_color_hex(PINK), .opa = LV_OPA_COVER, .frac = 255};
        lv_draw_triangle(layer, &triangle);
    }
}

/* --- Positions between two pixels --- */

/* Each column moves its shapes by one quarter of a pixel, and the end of the arc by one fifth of a degree. The software renderer rounds them. */
static void draw_between_pixels(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    for (int32_t i = 0; i < 5; i++) {
        const float left = (float)(8 + i * 60);
        const float part = (float)i * 0.25f;
        lv_draw_line_dsc_t line;
        lv_draw_line_dsc_init(&line);
        line.color = lv_color_hex(BLUE);
        line.width = 2;
        line.p1 = (lv_point_precise_t){left, 10.0f + part};
        line.p2 = (lv_point_precise_t){left + 44.0f, 14.0f + part};
        lv_draw_line(layer, &line);

        lv_draw_triangle_dsc_t triangle;
        lv_draw_triangle_dsc_init(&triangle);
        triangle.color = lv_color_hex(DARK);
        triangle.p[0] = (lv_point_precise_t){left + part, 30.0f};
        triangle.p[1] = (lv_point_precise_t){left + part + 40.0f, 50.0f};
        triangle.p[2] = (lv_point_precise_t){left + part, 70.0f};
        lv_draw_triangle(layer, &triangle);

        lv_draw_arc_dsc_t arc;
        lv_draw_arc_dsc_init(&arc);
        arc.color = lv_color_hex(PINK);
        arc.center = (lv_point_t){26 + i * 60, 130};
        arc.radius = 24;
        arc.width = 8;
        arc.start_angle = 180.0f;
        arc.end_angle = 300.0f + part * 4.0f / 5.0f;
        lv_draw_arc(layer, &arc);
    }
}

int main(void)
{
    start_test(304, 220);
    (void)start_drawing(draw_lines, NULL);
    emp_check_image("lines");
    (void)start_drawing(draw_arcs, NULL);
    emp_check_image("arcs");
    (void)start_drawing(draw_triangles, NULL);
    emp_check_image("triangles");
    (void)start_drawing(draw_between_pixels, NULL);
    emp_check_image("between_pixels");
    return stop_test();
}
