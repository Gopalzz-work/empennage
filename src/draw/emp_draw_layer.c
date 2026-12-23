/* The layers of LVGL. LVGL draws a widget into a layer first if its opacity, its rotation or its round corners change the
 * widget together with its children. Each layer has a texture of the pool, and the layer is the user of the texture. */

#include "draw_private.h"

bool emp_draw_layer_surface(const lv_layer_t *layer, emp_draw_surface_t *surface, bool *is_new)
{
    const uint32_t width = (uint32_t)lv_area_get_width(&layer->buf_area);
    const uint32_t height = (uint32_t)lv_area_get_height(&layer->buf_area);
    const emp_draw_pool_texture_t *texture = emp_draw_find_texture(layer);
    *is_new = texture == NULL;
    if (texture == NULL) {
        texture = emp_draw_take_texture(layer, width, height);
        if (texture == NULL) {
            return false;
        }
    }
    *surface = (emp_draw_surface_t){
        .texture = texture->texture,
        .width = texture->width,
        .height = texture->height,
        .origin = {layer->buf_area.x1, layer->buf_area.y1},
        .area = {.extent = {width, height}},
    };
    return true;
}

bool emp_draw_layer(emp_draw_frame_t *frame, const lv_draw_image_dsc_t *image, const lv_area_t *area,
                    const lv_area_t *clip)
{
    const lv_layer_t *layer = image->src;
    const emp_draw_pool_texture_t *texture = emp_draw_find_texture(layer);
    if (texture == NULL) {
        return true; /* LVGL did not draw into the layer. */
    }
    const emp_draw_pixels_t pixels = {
        .texture = texture->texture,
        .width = (uint32_t)lv_area_get_width(&layer->buf_area),
        .height = (uint32_t)lv_area_get_height(&layer->buf_area),
        .has_color = layer->color_format != LV_COLOR_FORMAT_A8,
    };
    return emp_draw_pixels(frame, &pixels, image, area, clip);
}
