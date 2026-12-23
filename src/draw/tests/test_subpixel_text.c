/* Subpixel text in the two pixel orders, and each case that uses grayscale text. */

#include <emp_internal/gpu.h>
#include <emp_internal/text.h>
#include <empennage/renderer.h>
#include <empennage/testkit.h>
#include <lvgl.h>

enum { WIDTH = 320, HEIGHT = 200 };

/* Starts an app with an empty white screen that does not depend on a theme. */
static lv_obj_t *start(emp_subpixel_t subpixel_text)
{
    const emp_test_desc_t desc = {.config.subpixel_text = subpixel_text, .width = WIDTH, .height = HEIGHT};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    return screen;
}

static void stop(void)
{
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

static const lv_font_t *get_font(int32_t size)
{
    const lv_font_t *font = NULL;
    emp_check(emp_text_font("Inter", 400, size, &font) == EMP_OK, "the font exists");
    return font;
}

static lv_obj_t *add_label(lv_obj_t *parent, const char *text, int32_t size, int32_t x, int32_t y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    lv_obj_set_style_text_font(label, get_font(size), 0);
    lv_obj_set_style_text_color(label, lv_color_black(), 0);
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    return label;
}

/* Text of different sizes, colors and backgrounds */
static void add_sample(lv_obj_t *screen)
{
    (void)add_label(screen, "Subpixel text is sharper: 4KXx {+} 0123", 12, 6, 4);
    (void)add_label(screen, "Subpixel text is sharper: 4KXx {+}", 16, 6, 22);
    (void)add_label(screen, "|llIiH| stems", 30, 6, 46);
    (void)add_label(screen, LV_SYMBOL_OK " Symbols, missing: \xF4\x8F\xBF\xBD", 14, 6, 90);
    lv_obj_set_style_text_color(add_label(screen, "Red text", 18, 200, 50), lv_color_hex(0xDC2626), 0);
    lv_obj_set_style_text_opa(add_label(screen, "Half opacity", 18, 200, 72), LV_OPA_50, 0);

    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, 0, 112);
    lv_obj_set_size(box, WIDTH, 40);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x18181B), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(add_label(box, "White on black", 16, 6, 8), lv_color_white(), 0);
    lv_obj_set_style_text_color(add_label(box, "Blue on black", 16, 160, 8), lv_color_hex(0x60A5FA), 0);

    /* The letters touch the left edge and the bottom edge of the window. */
    (void)add_label(screen, "AVj the edges of the window", 24, 0, HEIGHT - 28);
}

static void check_orders(void)
{
    add_sample(start(EMP_SUBPIXEL_RGB));
    emp_check_image("subpixel_rgb");
    stop();
    add_sample(start(EMP_SUBPIXEL_BGR));
    emp_check_image("subpixel_bgr");
    stop();
}

/* All of these cases must have the same image. */
static void check_grayscale(void)
{
    add_sample(start(EMP_SUBPIXEL_OFF));
    emp_check_image("subpixel_grayscale");
    stop();

    add_sample(start(EMP_SUBPIXEL_AUTO)); /* A windowless app has no monitor, thus the pixel order is not known. */
    emp_check_image("subpixel_grayscale");
    stop();

    emp_gpu_simulate_no_dual_source();
    add_sample(start(EMP_SUBPIXEL_RGB));
    emp_renderer_info_t info;
    emp_check(emp_renderer_info(&info) == EMP_OK && !info.dual_source_blending, "the GPU has no dual-source blending");
    emp_check_image("subpixel_grayscale");
    stop();
}

static void draw_letters(lv_event_t *event)
{
    lv_draw_letter_dsc_t letter;
    lv_draw_letter_dsc_init(&letter);
    letter.font = lv_obj_get_style_text_font(lv_event_get_target_obj(event), 0);
    letter.unicode = 'H';
    for (int32_t i = 0; i < 8; i++) {
        letter.rotation = i * 900; /* The letters 0 and 4 are upright, because LVGL uses 0.1 degrees. */
        lv_draw_letter(lv_event_get_layer(event), &letter, &(lv_point_t){20 + i * 36, 60});
    }
}

/* Only the upright letters are subpixel text. */
static void check_rotation(void)
{
    lv_obj_t *screen = start(EMP_SUBPIXEL_RGB);
    (void)add_label(screen, "Two letters have colors:", 16, 6, 6);
    lv_obj_set_style_text_font(screen, get_font(24), 0);
    emp_check(lv_obj_add_event_cb(screen, draw_letters, LV_EVENT_DRAW_MAIN_END, NULL) != NULL,
              "the test draws the letters");
    lv_obj_t *arc = lv_arclabel_create(screen);
    lv_obj_remove_style_all(arc);
    lv_obj_set_style_text_font(arc, get_font(20), 0);
    lv_obj_set_size(arc, 200, 200);
    lv_obj_set_pos(arc, 60, 100);
    lv_arclabel_set_radius(arc, 70);
    lv_arclabel_set_angle_start(arc, 180);
    lv_arclabel_set_angle_size(arc, 180);
    lv_arclabel_set_text_static(arc, "Text on a circle");
    emp_check_image("subpixel_rotation");
    stop();
}

static lv_obj_t *add_box(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height, const char *text)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    (void)add_label(box, text, 16, 6, 6);
    return box;
}

/* The pixels of a layer can be transparent, thus its text is grayscale. The text outside the layers has colors. */
static void check_layers(void)
{
    lv_obj_t *screen = start(EMP_SUBPIXEL_RGB);
    (void)add_box(screen, 0, 0, 160, 32, "No layer: |llIiH|");
    lv_obj_set_style_opa_layered(add_box(screen, 160, 0, 160, 32, "Opacity: |llIiH|"), LV_OPA_80, 0);
    lv_obj_set_style_transform_scale(add_box(screen, 0, 36, 150, 32, "Scale: |llIiH|"), 320, 0);
    lv_obj_set_style_transform_rotation(add_box(screen, 200, 40, 110, 32, "Turned: |llIiH|"), 100, 0);

    /* The app draws again after the layers. */
    (void)add_box(screen, 0, 80, 160, 32, "No layer: |llIiH|");

    /* LVGL uses layers only for the rows that contain a round corner. */
    lv_obj_t *round = add_box(screen, 6, 116, 180, 80, "Corner: |llIiH|\nCenter: |llIiH|\nCorner: |llIiH|");
    lv_obj_set_style_bg_color(round, lv_color_hex(0xE4E4E7), 0);
    lv_obj_set_style_bg_opa(round, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(round, 24, 0);
    lv_obj_set_style_clip_corner(round, true, 0);
    emp_check_image("subpixel_layers");
    stop();
}

/* docs/renderers.md gives the largest width of a letter with subpixel text. The wider letter W is grayscale. */
static void check_large_letter(void)
{
    lv_obj_t *screen = start(EMP_SUBPIXEL_RGB);
    lv_obj_set_style_text_color(add_label(screen, "Il", 900, -60, -500), lv_color_hex(0x2563EB), 0);
    (void)add_label(screen, "W", 900, -400, -600);
    emp_check_image("subpixel_large_letter");
    stop();
}

int main(void)
{
    emp_renderer_info_t info;
    (void)start(EMP_SUBPIXEL_OFF);
    emp_check(emp_renderer_info(&info) == EMP_OK, "the renderer reports its features");
    stop();
    if (!info.dual_source_blending) {
        emp_check_skip("The GPU has no dual-source blending.");
        return emp_check_exit_code();
    }
    check_orders();
    check_grayscale();
    check_rotation();
    check_layers();
    check_large_letter();
    return emp_check_exit_code();
}
