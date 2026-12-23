/* The layout in a narrow, a medium and a wide window, and the mouse. */

#include "gallery_steps.h"

/* The images are so low that they show only the first items of the navigation. Thus a new component page, which comes
 * later in the list, does not change them. */
enum { HEIGHT = 600, IMAGE_HEIGHT = 164 };

typedef struct window_size {
    const char *image;
    int32_t width;
    bool side_by_side; /* The navigation is at the left of the page, and not above it. */
    int32_t navigation_width;
} window_size_t;

/* The smallest width is min_width of the window in main.c. */
static const window_size_t sizes[] = {
    {"layout_narrow", 360, false, 360},
    {"layout_medium", 800, true, 176},
    {"layout_wide", 1100, true, 240},
};

/* No widget is outside of its parent. The components have their own tests, and a scroll position is not an error. */
static lv_obj_tree_walk_res_t check_width(lv_obj_t *widget, void *user_data)
{
    lv_area_t area;
    lv_area_t parent;
    bool *fits = user_data;
    lv_obj_get_coords(widget, &area);
    lv_obj_get_coords(lv_obj_get_parent(widget), &parent);
    *fits = *fits && area.x1 >= parent.x1 && area.x2 <= parent.x2;
    return emp_accessibility_role(widget) != EMP_ROLE_NONE ? LV_OBJ_TREE_WALK_SKIP_CHILDREN : LV_OBJ_TREE_WALK_NEXT;
}

static bool shows_item(const gallery_t *gallery)
{
    lv_area_t list;
    lv_area_t item;
    lv_obj_get_coords(gallery->navigation, &list);
    lv_obj_get_coords(lv_obj_get_child(gallery->navigation, (int32_t)gallery->page), &item);
    return item.x1 >= list.x1 && item.y1 >= list.y1 && item.x2 <= list.x2 && item.y2 <= list.y2;
}

static void check_size(const gallery_t *gallery, const window_size_t *size)
{
    emp_check(emp_test_resize(size->width, HEIGHT) == EMP_OK && emp_test_run(1000) == EMP_OK, "the window has a new size");
    lv_area_t navigation;
    lv_area_t content;
    lv_obj_get_coords(gallery->navigation, &navigation);
    lv_obj_get_coords(gallery->content, &content);
    emp_check(lv_area_get_width(&navigation) == size->navigation_width, "the navigation has the width for the window");
    emp_check(size->side_by_side ? content.x1 > navigation.x2 && content.y1 == navigation.y1
                                 : content.y1 > navigation.y2 && content.x1 == navigation.x1,
              "the navigation is at the correct side");
    emp_check(content.x2 == size->width - 1 && content.y2 == HEIGHT - 1, "the page fills the window");
    emp_check(shows_item(gallery), "the user sees the selected item");
    bool fits = true;
    lv_obj_tree_walk(gallery->content, check_width, &fits);
    emp_check(fits, "the page has no part outside of its parent");
}

/* emp_last_error is only for the create functions, thus it does not have the reason here. */
static void check_error(void)
{
    gallery_t gallery;
    emp_check(gallery_create(&gallery, NULL) == EMP_ERROR_INVALID_ARGUMENT && emp_last_error() == EMP_OK,
              "the gallery returns the reason of an error");
}

int main(void)
{
    gallery_t gallery;
    start_gallery(&gallery, 800, HEIGHT);
    check_error();
    for (size_t page = 0; page < gallery_page_count(); page++) {
        emp_check(gallery_open_page(&gallery, page) == EMP_OK, "the app opens a page");
        for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
            check_size(&gallery, &sizes[i]);
        }
    }
    /* The user clicks the first item. The wide window shows all items. */
    emp_check(emp_test_click(lv_obj_get_child(gallery.navigation, 0)) == EMP_OK && gallery.page == 0U,
              "a click opens the page");
    emp_check(focused_widget(&gallery) == gallery.navigation, "a click gives the focus to the navigation");
    emp_check(emp_test_mouse_move(1, 1) == EMP_OK, "the mouse leaves the navigation");
    press(LV_KEY_NEXT, 0);
    press(LV_KEY_PREV, 0); /* The focus ring is visible after a key. */
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        emp_check(emp_test_resize(sizes[i].width, IMAGE_HEIGHT) == EMP_OK && emp_test_run(1000) == EMP_OK,
                  "the window has a new size");
        emp_check_image(sizes[i].image);
    }
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
