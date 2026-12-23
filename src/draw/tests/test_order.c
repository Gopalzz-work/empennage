/* Overlapping items keep their order. Each item covers a part of the items before it. The types of the items change, thus
 * an item in the wrong order or a missing item changes the image. */

#include <empennage/testkit.h>
#include <lvgl.h>

enum {
    WIDTH = 320,
    HEIGHT = 240,
    ITEM_COUNT = 1000, /* The renderer needs several batches for them. */
    TYPE_COUNT = 6
};

static lv_color_t color_of(int32_t index)
{
    static const uint32_t colors[] = {0xEF4444, 0xF59E0B, 0x22C55E, 0x06B6D4, 0x3B82F6, 0xA855F7, 0x27272A};
    return lv_color_hex(colors[index % (int32_t)(sizeof(colors) / sizeof(colors[0]))]);
}

/* The box item becomes one or more draw tasks. */
static lv_draw_rect_dsc_t make_item(int32_t index)
{
    lv_draw_rect_dsc_t item;
    lv_draw_rect_dsc_init(&item);
    item.bg_color = color_of(index);
    switch (index % TYPE_COUNT) {
    case 0: /* a square box */
        break;
    case 1: /* a rounded box that is partly transparent */
        item.radius = 10;
        item.bg_opa = LV_OPA_60;
        break;
    case 2: /* a border without a background */
        item.bg_opa = LV_OPA_TRANSP;
        item.radius = 8;
        item.border_width = 5;
        item.border_color = color_of(index);
        break;
    case 3: /* a gradient */
        item.radius = 6;
        item.bg_grad.dir = LV_GRAD_DIR_VER;
        item.bg_grad.stops[0].color = color_of(index);
        item.bg_grad.stops[0].opa = LV_OPA_COVER;
        item.bg_grad.stops[1].color = lv_color_white();
        item.bg_grad.stops[1].opa = LV_OPA_COVER;
        break;
    default: /* a shadow, a box, a border and an outline */
        item.radius = 12;
        item.shadow_width = 16;
        item.shadow_offset_y = 4;
        item.shadow_opa = LV_OPA_70;
        item.border_width = 2;
        item.border_color = lv_color_white();
        item.outline_width = 2;
        item.outline_color = color_of(index + 3);
        break;
    }
    return item;
}

static void draw_text(lv_layer_t *layer, int32_t index, const lv_area_t *area)
{
    lv_draw_label_dsc_t text;
    lv_draw_label_dsc_init(&text);
    text.text = "Order";
    text.color = color_of(index);
    lv_draw_label(layer, &text, area);
}

static void draw_items(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    for (int32_t i = 0; i < ITEM_COUNT; i++) {
        const int32_t x = i * 37 % (WIDTH - 40);
        const int32_t y = i * 23 % (HEIGHT - 32);
        const lv_area_t area = {.x1 = x, .y1 = y, .x2 = x + 39, .y2 = y + 31};
        if (i % TYPE_COUNT == TYPE_COUNT - 1) {
            draw_text(layer, i, &area);
            continue;
        }
        const lv_draw_rect_dsc_t item = make_item(i);
        lv_draw_rect(layer, &item, &area);
    }
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    lv_obj_t *canvas = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(canvas);
    lv_obj_set_size(canvas, WIDTH, HEIGHT);
    lv_obj_set_style_bg_color(canvas, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(canvas, LV_OPA_COVER, 0);
    emp_check(lv_obj_add_event_cb(canvas, draw_items, LV_EVENT_DRAW_MAIN_END, NULL) != NULL, "the test draws the items");
    emp_check_image("order");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
