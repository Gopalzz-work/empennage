/* The edges of styled widgets are smooth at each display scale, and a changed area fits to the pixels around it. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>

static lv_obj_t *add_widget(const emp_style_t *style, int32_t x, int32_t y, int32_t width, int32_t height)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(widget);
    lv_obj_set_scrollable(widget, false);
    const float scale = emp_display_scale(lv_obj_get_display(widget));
    lv_obj_set_pos(widget, (int32_t)((float)x * scale), (int32_t)((float)y * scale));
    lv_obj_set_size(widget, (int32_t)((float)width * scale), (int32_t)((float)height * scale));
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    return widget;
}

/* Returns the card. */
static lv_obj_t *add_widgets(void)
{
    static const emp_style_t page = {.bg = EMP_ZINC_100};
    static const emp_style_t card = {.bg = EMP_WHITE, .radius = EMP_RADIUS_XL, .border = 1,
                                     .border_color = EMP_ZINC_300, .shadow = EMP_SHADOW_LG};
    static const emp_style_t button = {.bg = EMP_BLUE_600, .radius = EMP_RADIUS_MD, .outline = 2,
                                       .outline_offset = 2, .outline_color = EMP_BLUE_300};
    static const emp_style_t pill = {.gradient = EMP_GRADIENT_TO_RIGHT, .from = EMP_BLUE_500, .to = EMP_PINK_500,
                                     .radius = EMP_RADIUS_FULL};
    static const emp_style_t ring = {.border = 3, .border_color = EMP_ZINC_800, .radius = EMP_RADIUS_FULL};
    static const emp_style_t tab = {.border = 3, .border_color = EMP_BLUE_600, .radius = EMP_RADIUS_LG,
                                    .border_sides = EMP_SIDE_TOP | EMP_SIDE_LEFT};
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    lv_obj_remove_style_all(screen);
    emp_check(emp_style_apply(screen, &page) == EMP_OK, "the screen accepts the style");
    lv_obj_t *result = add_widget(&card, 16, 12, 128, 80);
    (void)add_widget(&button, 28, 24, 48, 20);
    (void)add_widget(&pill, 28, 56, 64, 9);
    (void)add_widget(&ring, 104, 24, 27, 27);
    (void)add_widget(&tab, 104, 60, 28, 20);
    return result;
}

/* LVGL draws only the changed area again. The image must stay equal. */
static void change_part(lv_obj_t *card)
{
    lv_area_t area;
    lv_obj_get_coords(card, &area);
    area.x1 += 7;
    area.y1 += 5;
    area.x2 += 9; /* also a part of the shadow */
    area.y2 -= 21;
    (void)lv_obj_invalidate_area(card, &area);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a part of the window again");
}

int main(void)
{
    static const float scales[] = {1.0f, 1.25f, 1.5f, 2.0f};
    static const char *const names[] = {"scale_100", "scale_125", "scale_150", "scale_200"};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 160, .height = 112}) == EMP_OK, "the test app starts");
    for (size_t i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
        emp_check(emp_test_set_scale(scales[i]) == EMP_OK, "the window changes its display scale");
        lv_obj_t *card = add_widgets();
        emp_check_image(names[i]);
        change_part(card);
        emp_check_image(names[i]);
    }
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
