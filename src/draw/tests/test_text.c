/* The color, the opacity, the clip area and the rotation of text. The tests of the text module show the fonts. */

#include <empennage/style.h>
#include <empennage/testkit.h>
#include <lvgl.h>

enum { WIDTH = 320, HEIGHT = 240 };

/* Starts an empty screen that does not depend on a theme. */
static lv_obj_t *clear_screen(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0xF4F4F5), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    return screen;
}

static lv_obj_t *add_box(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height, uint32_t color)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    lv_obj_set_style_bg_color(box, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    return box;
}

static lv_obj_t *add_label(lv_obj_t *parent, const char *text, int32_t x, int32_t y)
{
    static const emp_style_t style = {.font = EMP_FONT_SANS, .text_size = EMP_TEXT_XL, .text_color = EMP_ZINC_900};
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    emp_check(emp_style_apply(label, &style) == EMP_OK, "the label accepts the style");
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    return label;
}

/* --- Colors --- */

static void check_colors(void)
{
    static const struct {
        uint32_t color;
        lv_opa_t opa;
    } colors[] = {{0xDC2626, LV_OPA_COVER}, {0x16A34A, LV_OPA_70}, {0x2563EB, LV_OPA_40}, {0xFFFFFF, LV_OPA_COVER},
                  {0xFFFFFF, LV_OPA_50}};
    lv_obj_t *screen = clear_screen();
    (void)add_box(screen, 80, 0, 80, HEIGHT, 0x1E3A8A);
    for (int32_t i = 0; i < (int32_t)(sizeof(colors) / sizeof(colors[0])); i++) {
        lv_obj_t *label = add_label(screen, "Empennage", 30, 6 + i * 30);
        lv_obj_set_style_text_color(label, lv_color_hex(colors[i].color), 0);
        lv_obj_set_style_text_opa(label, colors[i].opa, 0);
    }

    lv_obj_t *selected = add_label(screen, "Selected text", 170, 6);
    lv_label_set_text_selection_start(selected, 2);
    lv_label_set_text_selection_end(selected, 10);
    lv_obj_set_style_text_color(selected, lv_color_white(), LV_PART_SELECTED);
    lv_obj_set_style_bg_color(selected, lv_color_hex(0x7C3AED), LV_PART_SELECTED);
    lv_obj_t *colored = add_label(screen, "Two #ea580c colors#", 170, 36);
    lv_label_set_recolor(colored, true);
    lv_obj_t *lines = add_label(screen, "Two lines", 170, 66);
    lv_obj_set_style_text_decor(lines, LV_TEXT_DECOR_UNDERLINE | LV_TEXT_DECOR_STRIKETHROUGH, 0);
    (void)add_label(screen, LV_SYMBOL_OK " " LV_SYMBOL_SAVE " Symbols", 170, 96);
    (void)add_label(screen, "Missing: \xF4\x8F\xBF\xBD", 170, 126);
    lv_obj_t *fallback = add_label(screen, "LVGL font \xF4\x8F\xBF\xBD", 170, 160);
    lv_obj_set_style_text_font(fallback, lv_font_get_default(), 0);
    emp_check_image("text_colors");
}

/* --- Clip area --- */

/* The parent of a label hides the text outside its area. */
static void check_clip(void)
{
    lv_obj_t *screen = clear_screen();
    static const lv_point_t positions[] = {{-7, -9}, {30, -9}, {-7, 25}, {30, 25}};
    for (int32_t i = 0; i < 4; i++) {
        lv_obj_t *box = add_box(screen, 20 + i % 2 * 150, 20 + i / 2 * 60, 120, 44, 0xFFFFFF);
        (void)add_label(box, "Clip Clip Clip", positions[i].x, positions[i].y);
    }
    (void)add_label(screen, "The edge of the window", 200, 228);
    (void)add_label(screen, "The edge of the window", -60, 200);
    emp_check_image("text_clip");

    /* A small change draws only a part of each letter again. The other pixels stay. */
    (void)add_box(screen, 60, 30, 3, 90, 0xF59E0B);
    emp_check_image("text_clip_changed");
}

/* --- Rotation --- */

static void draw_letters(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_draw_letter_dsc_t letter;
    lv_draw_letter_dsc_init(&letter);
    letter.font = lv_obj_get_style_text_font(lv_event_get_target_obj(event), 0);
    letter.color = lv_color_hex(0x1D4ED8);
    for (int32_t i = 0; i < 12; i++) {
        letter.unicode = 'F';
        letter.rotation = i * 300;
        letter.opa = i % 2 == 0 ? LV_OPA_COVER : LV_OPA_50;
        lv_draw_letter(layer, &letter, &(lv_point_t){30 + i % 6 * 52, 40 + i / 6 * 52});
    }

    /* The letters of a label turn around their own start. */
    lv_draw_label_dsc_t label;
    lv_draw_label_dsc_init(&label);
    label.font = letter.font;
    label.text = "Rotated";
    label.rotation = -200;
    lv_draw_label(layer, &label, &(lv_area_t){.x1 = 8, .y1 = 150, .x2 = 160, .y2 = 190});
}

static void check_rotation(void)
{
    static const emp_style_t style = {.font = EMP_FONT_SANS, .text_size = EMP_TEXT_4XL};
    static const emp_style_t arc_style = {.text_size = EMP_TEXT_XL, .text_color = EMP_ROSE_700};
    lv_obj_t *canvas = add_box(clear_screen(), 0, 0, WIDTH, HEIGHT, 0xFFFFFF);
    emp_check(emp_style_apply(canvas, &style) == EMP_OK, "the canvas has a font");
    emp_check(lv_obj_add_event_cb(canvas, draw_letters, LV_EVENT_DRAW_MAIN_END, NULL) != NULL,
              "the test draws the letters");

    lv_obj_t *arc = lv_arclabel_create(canvas);
    lv_obj_remove_style_all(arc);
    emp_check(emp_style_apply(arc, &arc_style) == EMP_OK, "the round text accepts the style");
    lv_obj_set_size(arc, 150, 150);
    lv_obj_set_pos(arc, 168, 128);
    lv_arclabel_set_radius(arc, 50);
    lv_arclabel_set_angle_start(arc, 180);
    lv_arclabel_set_angle_size(arc, 180);
    lv_arclabel_set_text_static(arc, "Text on a circle");
    emp_check_image("text_rotation");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    check_colors();
    check_clip();
    check_rotation();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
