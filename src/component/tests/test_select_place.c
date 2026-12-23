/* The open list is beside the select and stays inside the window. */

#include "select_app.h"

static select_app_t app;

static lv_area_t place_of(const lv_obj_t *widget)
{
    lv_area_t place;
    lv_obj_get_coords(widget, &place);
    return place;
}

/* The list, with its border, is in the window, and the ring is visible. */
static void check_inside(const char *active)
{
    emp_check(emp_test_run(0) == EMP_OK && select_app_list() != NULL, "the list is open");
    if (select_app_list() == NULL) {
        return;
    }
    const lv_area_t list = place_of(select_app_list());
    const lv_display_t *display = lv_obj_get_display(emp_test_screen());
    emp_check(list.x1 >= 0 && list.y1 >= 0 && list.x2 < lv_display_get_horizontal_resolution(display) &&
                  list.y2 < lv_display_get_vertical_resolution(display),
              "the list is inside the window");
    emp_check(select_app_active(active), "the item with the ring is visible");
}

static int32_t gap_below(const lv_obj_t *select)
{
    return place_of(select_app_list()).y1 - place_of(select).y2 - 1;
}

static int32_t gap_above(const lv_obj_t *select)
{
    return place_of(select).y1 - place_of(select_app_list()).y2 - 1;
}

static void open_at(lv_obj_t *select, int32_t x, int32_t y)
{
    lv_obj_set_pos(select, x, y);
    emp_check(emp_test_run(0) == EMP_OK, "the select moves");
    if (select_app_list() == NULL) {
        lv_group_focus_obj(select);
        select_app_key(LV_KEY_ENTER);
    }
}

static void close_list(void)
{
    select_app_key(LV_KEY_ESC);
    emp_check(select_app_list() == NULL, "the list closes");
}

static void check_sides(void)
{
    lv_obj_t *select = select_app_add(emp_test_screen(), &app, 1);
    const int32_t full = SELECT_ROWS_MAX * SELECT_ROW_HEIGHT + SELECT_FRAME;
    open_at(select, 20, 10);
    check_inside("Berlin");
    lv_area_t list = place_of(select_app_list());
    emp_check(gap_below(select) == 4 && lv_area_get_height(&list) == full, "the list is below the select");
    emp_check(list.x1 == 20 && lv_area_get_width(&list) == 200, "the list is as wide as the select");
    close_list();

    open_at(select, 20, 440);
    check_inside("Berlin");
    emp_check(gap_above(select) == 4, "the list is above the select, because it has more space there");
    close_list();

    /* No side has space for all rows. */
    emp_check(emp_test_resize(400, 400) == EMP_OK, "the window is smaller");
    open_at(select, 20, 100);
    check_inside("Berlin");
    list = place_of(select_app_list());
    emp_check(gap_below(select) == 4 && list.y2 == 400 - 4 - 1, "the list uses all space below");
    select_app_key(LV_KEY_END);
    check_inside("Zurich");
    close_list();
    open_at(select, 20, 250);
    check_inside("Berlin");
    emp_check(gap_above(select) == 4 && place_of(select_app_list()).y1 == 4, "the list uses all space above");
    close_list();
    emp_check(emp_test_resize(400, 500) == EMP_OK, "the window has its first size");
    lv_obj_delete(select);
}

/* A select that is partly outside, and a window that is too small for both. */
static void check_edges(void)
{
    static const emp_style_t narrow = {.w = 10};
    lv_obj_t *select = select_app_add(emp_test_screen(), &app, 13);
    open_at(select, 300, 10);
    check_inside("Zurich");
    close_list();
    open_at(select, -100, -20);
    check_inside("Zurich");
    close_list();
    emp_check(emp_test_resize(120, 100) == EMP_OK, "the window is very small");
    open_at(select, 0, 30);
    check_inside("Zurich");
    select_app_key(LV_KEY_HOME);
    check_inside("Hamburg");
    close_list();
    emp_check(emp_test_resize(400, 500) == EMP_OK && emp_style_apply(select, &narrow) == EMP_OK, "the select is narrow");
    open_at(select, 380, 30);
    check_inside("Zurich");
    const lv_area_t list = place_of(select_app_list());
    emp_check(lv_area_get_width(&list) == 96, "the list of a narrow select is wider");
    close_list();
    lv_obj_delete(select);
}

/* The window and the display scale change while the list is open. */
static void check_changes(void)
{
    static const float scales[] = {1.25f, 1.5f, 2, 3, 8, 1};
    lv_obj_t *select = select_app_add(emp_test_screen(), &app, 9);
    open_at(select, 20, 60);
    check_inside("Newark");
    emp_check(emp_test_resize(400, 200) == EMP_OK, "the window becomes smaller");
    check_inside("Newark");
    emp_check(emp_test_resize(150, 130) == EMP_OK, "the window becomes very small");
    check_inside("Newark");
    emp_check(emp_test_resize(400, 500) == EMP_OK, "the window becomes larger");
    check_inside("Newark");
    lv_area_t list = place_of(select_app_list());
    emp_check(gap_below(select) == 4 && lv_area_get_height(&list) == SELECT_ROWS_MAX * SELECT_ROW_HEIGHT + SELECT_FRAME,
              "the list has its full height again");
    for (size_t i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
        emp_check(emp_test_set_scale(scales[i]) == EMP_OK, "the display scale changes");
        check_inside("Newark");
        list = place_of(select_app_list());
        const lv_area_t closed = place_of(select);
        emp_check(list.x1 == closed.x1 && lv_area_get_width(&list) == lv_area_get_width(&closed),
                  "the list follows the select");
        const float height = (float)lv_obj_get_height(select_app_row("Newark"));
        emp_check(height >= 32 * scales[i] && height <= 34 * scales[i], "the rows follow the display scale");
    }
    select_app_click("Newark");
    emp_check(select_app_list() == NULL, "a click finds the row after the changes");
    lv_obj_delete(select);
}

static void check_scroll(void)
{
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, 300, 300);
    lv_obj_t *select = select_app_add(box, &app, 2);
    lv_obj_t *end = lv_obj_create(box);
    lv_obj_set_pos(end, 0, 900);
    open_at(select, 10, 200);
    check_inside("Hannover");
    emp_check(gap_above(select) == 4 || gap_below(select) == 4, "the list is beside the select");
    lv_obj_scroll_to_y(box, 100, LV_ANIM_OFF);
    check_inside("Hannover");
    emp_check(gap_below(select) == 4, "the list follows the select when its container scrolls");
    lv_obj_scroll_to_y(box, 600, LV_ANIM_OFF);
    check_inside("Hannover");
    lv_obj_scroll_to_y(box, 0, LV_ANIM_OFF);
    check_inside("Hannover");

    lv_obj_set_hidden(box, true);
    emp_check(emp_test_run(20) == EMP_OK && select_app_list() == NULL, "the list closes if the app hides the select");
    lv_obj_set_hidden(box, false);
    open_at(select, 10, 200);
    check_inside("Hannover");
    lv_obj_t *old_screen = emp_test_screen();
    lv_obj_t *new_screen = lv_obj_create(NULL);
    lv_screen_load(new_screen);
    emp_check(emp_test_run(20) == EMP_OK && select_app_list() == NULL, "the list closes with a different screen");
    lv_screen_load(old_screen);
    lv_obj_delete(new_screen);
    lv_obj_delete(box);
}

/* The list has the font of the select, also if it changes. */
static void check_font(void)
{
    static const emp_style_t large = {.text_size = EMP_TEXT_2XL, .weight = EMP_WEIGHT_BOLD, .tracking = EMP_TRACKING_WIDE};
    lv_obj_t *select = select_app_add(emp_test_screen(), &app, 2);
    open_at(select, 20, 60);
    check_inside("Hannover");
    const int32_t height = lv_obj_get_height(select_app_row("Hannover"));
    emp_check(emp_style_apply(select, &large) == EMP_OK, "the app changes the font");
    check_inside("Hannover");
    const lv_obj_t *label = lv_obj_get_child(select_app_row("Hannover"), 1);
    emp_check(lv_obj_get_style_text_font(label, LV_PART_MAIN) == lv_obj_get_style_text_font(select, LV_PART_MAIN) &&
                  lv_obj_get_style_text_letter_space(label, LV_PART_MAIN) ==
                      lv_obj_get_style_text_letter_space(select, LV_PART_MAIN),
              "the list has the font of the select");
    emp_check(lv_obj_get_height(select_app_row("Hannover")) > height, "the rows are higher");
    lv_obj_delete(select);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 400, .height = 500}) == EMP_OK, "the test app starts");
    check_sides();
    check_edges();
    check_changes();
    check_scroll();
    check_font();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
