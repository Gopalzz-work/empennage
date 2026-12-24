/* Rounded boxes, gradients, borders, outlines and shadows. The images contain cases that the style tests do not have. */

#include <empennage/testkit.h>
#include <lvgl.h>

enum { BLUE = 0x3B82F6, PINK = 0xEC4899, DARK = 0x27272A, LIGHT = 0xF4F4F5, WHITE = 0xFFFFFF };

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

/* Starts an empty screen that does not depend on a theme. */
static lv_obj_t *clear_screen(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(LIGHT), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    return screen;
}

/* --- Fills --- */

typedef struct fill {
    int32_t width;
    int32_t height;
    int32_t radius;
    lv_opa_t opa;
    lv_grad_dir_t direction;
    uint8_t start; /* the position of the first color, from 0 to 255 */
    uint8_t end;
    lv_opa_t end_opa;
} fill_t;

static void check_fills(void)
{
    static const fill_t fills[] = {
        {60, 40, 1, LV_OPA_COVER, LV_GRAD_DIR_NONE, 0, 255, LV_OPA_COVER},
        {60, 40, 12, LV_OPA_50, LV_GRAD_DIR_NONE, 0, 255, LV_OPA_COVER},
        {41, 41, LV_RADIUS_CIRCLE, LV_OPA_COVER, LV_GRAD_DIR_NONE, 0, 255, LV_OPA_COVER},
        {7, 40, LV_RADIUS_CIRCLE, LV_OPA_COVER, LV_GRAD_DIR_NONE, 0, 255, LV_OPA_COVER},
        {60, 40, 12, LV_OPA_COVER, LV_GRAD_DIR_HOR, 0, 255, LV_OPA_COVER},
        {60, 40, 12, LV_OPA_COVER, LV_GRAD_DIR_VER, 0, 255, LV_OPA_COVER},
        {60, 40, 0, LV_OPA_50, LV_GRAD_DIR_VER, 0, 255, LV_OPA_COVER},
        {60, 40, 0, LV_OPA_COVER, LV_GRAD_DIR_HOR, 0, 255, LV_OPA_TRANSP},
        {60, 40, 0, LV_OPA_COVER, LV_GRAD_DIR_HOR, 64, 192, LV_OPA_COVER},
        {60, 40, 0, LV_OPA_COVER, LV_GRAD_DIR_VER, 128, 128, LV_OPA_COVER},
    };
    lv_obj_t *screen = clear_screen();
    for (int32_t i = 0; i < (int32_t)(sizeof(fills) / sizeof(fills[0])); i++) {
        const fill_t *fill = &fills[i];
        lv_obj_t *box = add_box(screen, 16 + i % 4 * 76, 16 + i / 4 * 56, fill->width, fill->height, BLUE);
        lv_obj_set_style_radius(box, fill->radius, 0);
        lv_obj_set_style_bg_opa(box, fill->opa, 0);
        lv_obj_set_style_bg_grad_color(box, lv_color_hex(PINK), 0);
        lv_obj_set_style_bg_grad_dir(box, fill->direction, 0);
        lv_obj_set_style_bg_main_stop(box, fill->start, 0);
        lv_obj_set_style_bg_grad_stop(box, fill->end, 0);
        lv_obj_set_style_bg_grad_opa(box, fill->end_opa, 0);
    }
    emp_check_image("shapes_fills");
}

/* --- Borders and outlines --- */

typedef struct border {
    int32_t width; /* the size of the box */
    int32_t height;
    int32_t radius;
    int32_t border;
    lv_border_side_t sides;
    lv_opa_t border_opa;
    lv_opa_t opa; /* the opacity of the background */
} border_t;

static void check_borders(void)
{
    static const lv_border_side_t left_top = (lv_border_side_t)(LV_BORDER_SIDE_LEFT | LV_BORDER_SIDE_TOP);
    static const lv_border_side_t right_bottom = (lv_border_side_t)(LV_BORDER_SIDE_RIGHT | LV_BORDER_SIDE_BOTTOM);
    static const lv_border_side_t top_bottom = (lv_border_side_t)(LV_BORDER_SIDE_TOP | LV_BORDER_SIDE_BOTTOM);
    const border_t borders[] = {
        {60, 40, 14, 4, LV_BORDER_SIDE_FULL, LV_OPA_COVER, LV_OPA_COVER}, /* The inner radius is 10. */
        {60, 40, 14, 1, LV_BORDER_SIDE_FULL, LV_OPA_COVER, LV_OPA_COVER},
        {60, 40, 4, 10, LV_BORDER_SIDE_FULL, LV_OPA_COVER, LV_OPA_COVER}, /* The inner corners are square. */
        {60, 40, 14, 5, LV_BORDER_SIDE_FULL, LV_OPA_50, LV_OPA_COVER},
        {41, 41, LV_RADIUS_CIRCLE, 5, LV_BORDER_SIDE_FULL, LV_OPA_COVER, LV_OPA_TRANSP},
        {60, 40, LV_RADIUS_CIRCLE, 2, LV_BORDER_SIDE_FULL, LV_OPA_COVER, LV_OPA_TRANSP},
        {60, 40, 10, 30, LV_BORDER_SIDE_FULL, LV_OPA_COVER, LV_OPA_COVER}, /* The border covers the full box. */
        {60, 40, 0, 3, LV_BORDER_SIDE_FULL, LV_OPA_50, LV_OPA_TRANSP},
        {60, 40, 14, 4, LV_BORDER_SIDE_LEFT, LV_OPA_COVER, LV_OPA_COVER},
        {60, 40, 14, 4, left_top, LV_OPA_COVER, LV_OPA_COVER},
        {60, 40, 14, 4, right_bottom, LV_OPA_COVER, LV_OPA_COVER},
        {60, 40, 14, 4, top_bottom, LV_OPA_50, LV_OPA_COVER},
        {60, 40, 0, 4, left_top, LV_OPA_50, LV_OPA_COVER},
        {60, 40, 0, 4, LV_BORDER_SIDE_BOTTOM, LV_OPA_COVER, LV_OPA_COVER},
    };
    lv_obj_t *screen = clear_screen();
    for (int32_t i = 0; i < (int32_t)(sizeof(borders) / sizeof(borders[0])); i++) {
        const border_t *border = &borders[i];
        lv_obj_t *box = add_box(screen, 16 + i % 4 * 76, 4 + i / 4 * 48, border->width, border->height, WHITE);
        lv_obj_set_style_radius(box, border->radius, 0);
        lv_obj_set_style_bg_opa(box, border->opa, 0);
        lv_obj_set_style_border_color(box, lv_color_hex(DARK), 0);
        lv_obj_set_style_border_width(box, border->border, 0);
        lv_obj_set_style_border_side(box, border->sides, 0);
        lv_obj_set_style_border_opa(box, border->border_opa, 0);
    }
    emp_check_image("shapes_borders");
}

typedef struct outline {
    int32_t radius;
    int32_t width;
    int32_t space; /* between the box and the outline */
    lv_opa_t opa;
} outline_t;

static void check_outlines(void)
{
    static const outline_t outlines[] = {
        {0, 2, 0, LV_OPA_COVER}, {0, 3, 4, LV_OPA_50},                {8, 2, 2, LV_OPA_COVER},
        {8, 6, 0, LV_OPA_50},    {LV_RADIUS_CIRCLE, 3, 3, LV_OPA_50}, {8, 1, -4, LV_OPA_COVER},
    };
    lv_obj_t *screen = clear_screen();
    for (int32_t i = 0; i < (int32_t)(sizeof(outlines) / sizeof(outlines[0])); i++) {
        const outline_t *outline = &outlines[i];
        lv_obj_t *box = add_box(screen, 24 + i % 3 * 96, 24 + i / 3 * 80, 72, 48, WHITE);
        lv_obj_set_style_radius(box, outline->radius, 0);
        lv_obj_set_style_border_width(box, 1, 0);
        lv_obj_set_style_border_color(box, lv_color_hex(DARK), 0);
        lv_obj_set_style_outline_color(box, lv_color_hex(BLUE), 0);
        lv_obj_set_style_outline_width(box, outline->width, 0);
        lv_obj_set_style_outline_pad(box, outline->space, 0);
        lv_obj_set_style_outline_opa(box, outline->opa, 0);
    }
    emp_check_image("shapes_outlines");
}

/* --- Shadows --- */

typedef struct shadow {
    int32_t radius;
    int32_t width; /* the blur at the two sides of the edge together */
    int32_t spread;
    int32_t x;
    int32_t y;
    lv_opa_t opa;    /* the opacity of the shadow */
    lv_opa_t bg_opa; /* the opacity of the box */
} shadow_t;

static void check_shadows(void)
{
    static const shadow_t shadows[] = {
        {0, 20, 0, 0, 0, LV_OPA_COVER, LV_OPA_COVER},
        {8, 20, 0, 0, 0, LV_OPA_COVER, LV_OPA_COVER},
        {LV_RADIUS_CIRCLE, 15, 0, 0, 6, LV_OPA_50, LV_OPA_COVER},
        {8, 1, 0, 4, 4, LV_OPA_50, LV_OPA_COVER}, /* no blur */
        {8, 6, 4, 0, 0, LV_OPA_50, LV_OPA_COVER},
        {8, 12, -6, 0, 12, LV_OPA_50, LV_OPA_COVER},
        {8, 20, 0, 0, 4, LV_OPA_COVER, LV_OPA_TRANSP}, /* The shadow is not visible below a transparent box. */
        {8, 20, 0, 6, 6, LV_OPA_COVER, LV_OPA_50},
        {4, 60, 0, 0, 0, LV_OPA_COVER, LV_OPA_COVER}, /* The blur is larger than the box. */
        {0, 4, 0, 0, 2, LV_OPA_COVER, LV_OPA_COVER},  /* a small blur */
    };
    lv_obj_t *screen = clear_screen();
    for (int32_t i = 0; i < (int32_t)(sizeof(shadows) / sizeof(shadows[0])); i++) {
        const shadow_t *shadow = &shadows[i];
        lv_obj_t *box = add_box(screen, 24 + i % 5 * 60, 32 + i / 5 * 88, 36, 48, WHITE);
        lv_obj_set_style_radius(box, shadow->radius, 0);
        lv_obj_set_style_bg_opa(box, shadow->bg_opa, 0);
        lv_obj_set_style_shadow_color(box, lv_color_hex(DARK), 0);
        lv_obj_set_style_shadow_width(box, shadow->width, 0);
        lv_obj_set_style_shadow_spread(box, shadow->spread, 0);
        lv_obj_set_style_shadow_offset_x(box, shadow->x, 0);
        lv_obj_set_style_shadow_offset_y(box, shadow->y, 0);
        lv_obj_set_style_shadow_opa(box, shadow->opa, 0);
    }
    emp_check_image("shapes_shadows");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 200}) == EMP_OK, "the test app starts");
    check_fills();
    check_borders();
    check_outlines();
    check_shadows();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
