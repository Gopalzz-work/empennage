/* Images in each color format, with scale, rotation, color change, opacity, round corners and as tiles. */

#include "draw_test.h"
#include "image_data.h"

#include <empennage/testkit.h>

/* The images are on a background with two colors, thus a transparent part is visible. */
static void add_background(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    for (int32_t i = 0; i < 4; i++) {
        lv_obj_t *stripe = lv_obj_create(screen);
        lv_obj_remove_style_all(stripe);
        lv_obj_set_pos(stripe, 0, 20 + i * 60);
        lv_obj_set_size(stripe, lv_pct(100), 30);
        lv_obj_set_style_bg_color(stripe, lv_color_hex(0xFACC15), 0);
        lv_obj_set_style_bg_opa(stripe, LV_OPA_COVER, 0);
    }
}

static lv_obj_t *add_image(const image_data_t *data, int32_t x, int32_t y)
{
    lv_obj_t *image = lv_image_create(emp_test_screen());
    lv_image_set_src(image, &data->image);
    lv_obj_set_pos(image, x, y);
    return image;
}

static void check_formats(void)
{
    static const lv_color_format_t formats[] = {
        LV_COLOR_FORMAT_ARGB8888, LV_COLOR_FORMAT_ARGB8888_PREMULTIPLIED,
        LV_COLOR_FORMAT_XRGB8888, LV_COLOR_FORMAT_RGB888,
        LV_COLOR_FORMAT_RGB565,   LV_COLOR_FORMAT_RGB565A8,
        LV_COLOR_FORMAT_A8,       LV_COLOR_FORMAT_L8,
        LV_COLOR_FORMAT_AL88,
    };
    static image_data_t images[sizeof(formats) / sizeof(formats[0])];
    add_background();
    for (int32_t i = 0; i < (int32_t)(sizeof(formats) / sizeof(formats[0])); i++) {
        make_image(&images[i], formats[i]);
        (void)add_image(&images[i], 12 + i % 5 * 44, 12 + i / 5 * 60);
    }
    emp_check_image("image_formats");
}

static void check_transforms(const image_data_t *data)
{
    add_background();
    lv_image_set_scale(add_image(data, 20, 16), 128);
    lv_image_set_scale(add_image(data, 76, 20), 384);
    lv_image_set_scale(add_image(data, 160, 40), 768);

    lv_obj_t *wide = add_image(data, 20, 80);
    lv_image_set_pivot(wide, 0, 0);
    lv_image_set_scale_x(wide, 512);
    lv_image_set_scale_y(wide, 200);

    lv_image_set_rotation(add_image(data, 20, 130), 900);
    lv_image_set_rotation(add_image(data, 70, 130), 1800);
    lv_image_set_rotation(add_image(data, 120, 130), 300);
    lv_obj_t *turned = add_image(data, 180, 130);
    lv_image_set_rotation(turned, 3150);
    lv_image_set_scale(turned, 448);
    lv_obj_t *pixels = add_image(data, 60, 180);
    lv_image_set_rotation(pixels, 450);
    lv_image_set_antialias(pixels, false);
    emp_check_image("image_transforms");
}

static void check_effects(const image_data_t *data, const image_data_t *mask)
{
    add_background();
    lv_obj_set_style_image_opa(add_image(data, 12, 12), LV_OPA_50, 0);

    lv_obj_t *colored = add_image(data, 56, 12);
    lv_obj_set_style_image_recolor(colored, lv_color_hex(0xDC2626), 0);
    lv_obj_set_style_image_recolor_opa(colored, LV_OPA_60, 0);

    lv_obj_t *icon = add_image(mask, 100, 12);
    lv_obj_set_style_image_recolor(icon, lv_color_hex(0x16A34A), 0);
    lv_obj_t *weak_icon = add_image(mask, 144, 12);
    lv_obj_set_style_image_recolor(weak_icon, lv_color_hex(0x16A34A), 0);
    lv_obj_set_style_image_opa(weak_icon, LV_OPA_40, 0);
    lv_image_set_rotation(weak_icon, 200);

    lv_obj_set_style_radius(add_image(data, 12, 72), 8, 0);
    lv_obj_set_style_radius(add_image(mask, 56, 72), LV_RADIUS_CIRCLE, 0);

    lv_obj_t *turned = add_image(data, 100, 72);
    lv_obj_set_style_image_recolor(turned, lv_color_hex(0x2563EB), 0);
    lv_obj_set_style_image_recolor_opa(turned, LV_OPA_50, 0);
    lv_obj_set_style_image_opa(turned, LV_OPA_70, 0);
    lv_image_set_rotation(turned, 300);

    lv_obj_t *tiles = add_image(data, 12, 120);
    lv_obj_set_size(tiles, 100, 70);
    lv_image_set_inner_align(tiles, LV_IMAGE_ALIGN_TILE);

    lv_obj_t *background = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(background);
    lv_obj_set_pos(background, 130, 120);
    lv_obj_set_size(background, 90, 70);
    lv_obj_set_style_radius(background, 20, 0);
    lv_obj_set_style_bg_image_src(background, &data->image, 0);
    lv_obj_set_style_bg_image_tiled(background, true, 0);
    emp_check_image("image_effects");
}

int main(void)
{
    static image_data_t color_image;
    static image_data_t alpha_image;
    start_test(240, 220);
    make_image(&color_image, LV_COLOR_FORMAT_ARGB8888);
    make_image(&alpha_image, LV_COLOR_FORMAT_A8);
    check_formats();
    check_transforms(&color_image);
    check_effects(&color_image, &alpha_image);
    return stop_test();
}
