/* Overlapping items keep their order. Each item covers a part of the items before it. The types of the items change, thus
 * an item in the wrong order or a missing item changes the image. */

#include "draw_test.h"
#include "image_data.h"

#include <empennage/testkit.h>

enum {
    ITEM_WIDTH = 40,
    ITEM_HEIGHT = 32,
    WIDTH = 320,
    HEIGHT = 240,
    ITEM_COUNT = 1000
};

static lv_color_t color_of(int32_t index)
{
    static const uint32_t colors[] = {0xEF4444, 0xF59E0B, 0x22C55E, 0x06B6D4, 0x3B82F6, 0xA855F7, 0x27272A};
    return lv_color_hex(colors[index % (int32_t)(sizeof(colors) / sizeof(colors[0]))]);
}

/* --- Items. Each function draws one item in the area. --- */

static void draw_rounded_box(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_rect_dsc_t box;
    lv_draw_rect_dsc_init(&box);
    box.bg_color = color_of(index);
    box.radius = 10;
    box.bg_opa = LV_OPA_60;
    lv_draw_rect(layer, &box, area);
}

static void draw_border(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_rect_dsc_t box;
    lv_draw_rect_dsc_init(&box);
    box.bg_opa = LV_OPA_TRANSP;
    box.radius = 8;
    box.border_width = 5;
    box.border_color = color_of(index);
    lv_draw_rect(layer, &box, area);
}

static void draw_gradient(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_rect_dsc_t box;
    lv_draw_rect_dsc_init(&box);
    box.radius = 6;
    box.bg_grad.dir = LV_GRAD_DIR_VER;
    box.bg_grad.stops[0].color = color_of(index);
    box.bg_grad.stops[0].opa = LV_OPA_COVER;
    box.bg_grad.stops[1].color = lv_color_white();
    box.bg_grad.stops[1].opa = LV_OPA_COVER;
    lv_draw_rect(layer, &box, area);
}

static void draw_shadow(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_rect_dsc_t box;
    lv_draw_rect_dsc_init(&box);
    box.bg_color = color_of(index);
    box.radius = 12;
    box.shadow_width = 16;
    box.shadow_offset_y = 4;
    box.shadow_opa = LV_OPA_70;
    box.border_width = 2;
    box.border_color = lv_color_white();
    box.outline_width = 2;
    box.outline_color = color_of(index + 3);
    lv_draw_rect(layer, &box, area);
}

static void draw_line(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = color_of(index);
    line.width = 9;
    line.p1 = (lv_point_precise_t){area->x1, area->y2};
    line.p2 = (lv_point_precise_t){area->x2, area->y1};
    lv_draw_line(layer, &line);
}

static void draw_arc(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.color = color_of(index);
    arc.width = 6;
    arc.radius = ITEM_HEIGHT / 2;
    arc.center = (lv_point_t){area->x1 + ITEM_WIDTH / 2, area->y1 + ITEM_HEIGHT / 2};
    arc.start_angle = index % 360;
    arc.end_angle = arc.start_angle + 250;
    lv_draw_arc(layer, &arc);
}

static void draw_triangle(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_triangle_dsc_t triangle;
    lv_draw_triangle_dsc_init(&triangle);
    triangle.color = color_of(index);
    triangle.p[0] = (lv_point_precise_t){area->x1, area->y1};
    triangle.p[1] = (lv_point_precise_t){area->x2, area->y1 + 10};
    triangle.p[2] = (lv_point_precise_t){area->x1 + 12, area->y2};
    lv_draw_triangle(layer, &triangle);
}

static void draw_text(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_draw_label_dsc_t text;
    lv_draw_label_dsc_init(&text);
    text.text = "Text";
    text.color = color_of(index);
    lv_draw_label(layer, &text, area);
}

static void draw_image(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    static image_data_t data;
    if (data.image.data == NULL) {
        make_image(&data, LV_COLOR_FORMAT_ARGB8888);
    }
    lv_draw_image_dsc_t image;
    lv_draw_image_dsc_init(&image);
    image.src = &data.image;
    image.recolor = color_of(index);
    image.recolor_opa = LV_OPA_50;
    lv_draw_image(layer, &image, &(lv_area_t){area->x1, area->y1, area->x1 + IMAGE_WIDTH - 1, area->y1 + IMAGE_HEIGHT - 1});
}

/* A box and a text in a layer. LVGL deletes the layer. */
static void draw_layer(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    lv_layer_t *child = lv_draw_layer_create(layer, LV_COLOR_FORMAT_ARGB8888, area);
    emp_check(child != NULL, "LVGL makes a layer");
    draw_rounded_box(child, area, index + 1);
    draw_text(child, area, index);
    lv_draw_image_dsc_t image;
    lv_draw_image_dsc_init(&image);
    image.src = child;
    image.opa = LV_OPA_50;
    lv_draw_layer(layer, &image, area);
}

static void draw_blur(lv_layer_t *layer, const lv_area_t *area, int32_t index)
{
    (void)index;
    lv_draw_blur_dsc_t blur;
    lv_draw_blur_dsc_init(&blur);
    blur.blur_radius = 1;
    blur.corner_radius = 12;
    lv_draw_blur(layer, &blur, area);
}

static void draw_items(lv_event_t *event)
{
    static void (*const draw_functions[])(lv_layer_t *layer, const lv_area_t *area, int32_t index) = {
        draw_rounded_box, draw_line,     draw_text,   draw_border, draw_image, draw_arc,
        draw_gradient,    draw_triangle, draw_shadow, draw_layer,  draw_blur};
    lv_layer_t *layer = lv_event_get_layer(event);
    for (int32_t i = 0; i < ITEM_COUNT; i++) {
        const int32_t x = i * 37 % (WIDTH - ITEM_WIDTH);
        const int32_t y = i * 23 % (HEIGHT - ITEM_HEIGHT);
        const lv_area_t area = {.x1 = x, .y1 = y, .x2 = x + ITEM_WIDTH - 1, .y2 = y + ITEM_HEIGHT - 1};
        draw_functions[i % (int32_t)(sizeof(draw_functions) / sizeof(draw_functions[0]))](layer, &area, i);
    }
}

int main(void)
{
    start_test(WIDTH, HEIGHT);
    (void)start_drawing(draw_items, NULL);
    emp_check_image("order");
    return stop_test();
}
