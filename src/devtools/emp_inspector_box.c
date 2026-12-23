/* The areas of a widget, as in the box model of CSS. */

#include "inspector_private.h"

emp_box_t emp_box_of(const lv_obj_t *widget)
{
    emp_box_t box;
    lv_area_t *margin = &box.areas[EMP_BOX_MARGIN];
    lv_area_t *border = &box.areas[EMP_BOX_BORDER];
    lv_area_t *padding = &box.areas[EMP_BOX_PADDING];
    lv_area_t *content = &box.areas[EMP_BOX_CONTENT];
    lv_obj_get_coords(widget, border);
    margin->x1 = border->x1 - lv_obj_get_style_margin_left(widget, LV_PART_MAIN);
    margin->x2 = border->x2 + lv_obj_get_style_margin_right(widget, LV_PART_MAIN);
    margin->y1 = border->y1 - lv_obj_get_style_margin_top(widget, LV_PART_MAIN);
    margin->y2 = border->y2 + lv_obj_get_style_margin_bottom(widget, LV_PART_MAIN);
    /* The space of LVGL is the border and the padding. A side without a border has only the padding. */
    content->x1 = border->x1 + lv_obj_get_style_space_left(widget, LV_PART_MAIN);
    content->x2 = border->x2 - lv_obj_get_style_space_right(widget, LV_PART_MAIN);
    content->y1 = border->y1 + lv_obj_get_style_space_top(widget, LV_PART_MAIN);
    content->y2 = border->y2 - lv_obj_get_style_space_bottom(widget, LV_PART_MAIN);
    padding->x1 = content->x1 - lv_obj_get_style_pad_left(widget, LV_PART_MAIN);
    padding->x2 = content->x2 + lv_obj_get_style_pad_right(widget, LV_PART_MAIN);
    padding->y1 = content->y1 - lv_obj_get_style_pad_top(widget, LV_PART_MAIN);
    padding->y2 = content->y2 + lv_obj_get_style_pad_bottom(widget, LV_PART_MAIN);
    return box;
}

static bool is_area_equal(const lv_area_t *first, const lv_area_t *second)
{
    return first->x1 == second->x1 && first->x2 == second->x2 && first->y1 == second->y1 && first->y2 == second->y2;
}

bool emp_box_is_equal(const emp_box_t *first, const emp_box_t *second)
{
    bool is_equal = true;
    for (size_t i = 0; i < EMP_BOX_AREA_COUNT && is_equal; i++) {
        is_equal = is_area_equal(&first->areas[i], &second->areas[i]);
    }
    return is_equal;
}

lv_area_t emp_box_drawn_area(const emp_box_t *box)
{
    /* The margin can be negative, and the content can be larger than a small widget. */
    lv_area_t result = box->areas[0];
    for (size_t i = 1; i < EMP_BOX_AREA_COUNT; i++) {
        const lv_area_t *area = &box->areas[i];
        result.x1 = LV_MIN(result.x1, area->x1);
        result.y1 = LV_MIN(result.y1, area->y1);
        result.x2 = LV_MAX(result.x2, area->x2);
        result.y2 = LV_MAX(result.y2, area->y2);
    }
    return result;
}

static void fill(lv_layer_t *layer, uint32_t color, lv_area_t area)
{
    if (area.x1 > area.x2 || area.y1 > area.y2) {
        return; /* The widget has nothing on this side. */
    }
    lv_draw_fill_dsc_t fill_dsc;
    lv_draw_fill_dsc_init(&fill_dsc);
    fill_dsc.color = lv_color_hex(color);
    fill_dsc.opa = LV_OPA_60;
    lv_draw_fill(layer, &fill_dsc, &area);
}

/* Fills the space between two areas. The rectangles do not overlap, because the color is partly transparent. */
static void fill_ring(lv_layer_t *layer, uint32_t color, const lv_area_t *outer, const lv_area_t *inner)
{
    const int32_t top = LV_MIN(inner->y1 - 1, outer->y2);
    const int32_t bottom = LV_MAX(inner->y2 + 1, top + 1);
    fill(layer, color, (lv_area_t){outer->x1, outer->y1, outer->x2, top});
    fill(layer, color, (lv_area_t){outer->x1, bottom, outer->x2, outer->y2});
    const int32_t first_row = LV_MAX(outer->y1, top + 1);
    const int32_t last_row = LV_MIN(outer->y2, bottom - 1);
    const int32_t left = LV_MIN(inner->x1 - 1, outer->x2);
    const int32_t right = LV_MAX(inner->x2 + 1, left + 1);
    fill(layer, color, (lv_area_t){outer->x1, first_row, left, last_row});
    fill(layer, color, (lv_area_t){right, first_row, outer->x2, last_row});
}

void emp_box_draw(lv_layer_t *layer, const emp_box_t *box)
{
    static const uint32_t colors[EMP_BOX_AREA_COUNT] = {
        [EMP_BOX_MARGIN] = 0xF6B26B,  /* orange */
        [EMP_BOX_BORDER] = 0xFFD966,  /* yellow */
        [EMP_BOX_PADDING] = 0x93C47D, /* green */
        [EMP_BOX_CONTENT] = 0x6FA8DC, /* blue */
    };
    for (size_t i = 0; i + 1U < EMP_BOX_AREA_COUNT; i++) {
        fill_ring(layer, colors[i], &box->areas[i], &box->areas[i + 1U]);
    }
    fill(layer, colors[EMP_BOX_CONTENT], box->areas[EMP_BOX_CONTENT]);
}
