/* The box: descriptor, size, text color, mouse and errors. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <string.h>

static lv_obj_t *add_box(lv_obj_t *parent, const emp_box_desc_t *desc)
{
    lv_obj_t *box = emp_box_create(parent, desc);
    emp_check(box != NULL && emp_test_run(0) == EMP_OK, "the app creates a box");
    return box;
}

static void check_defaults(void)
{
    lv_obj_t *box = add_box(emp_test_screen(), NULL);
    emp_check(emp_accessibility_role(box) == EMP_ROLE_NONE && strcmp(emp_accessibility_name(box), "") == 0,
              "a box has no role and no name");
    emp_check(lv_obj_get_group(box) == NULL && !lv_obj_is_clickable(box) && !lv_obj_is_scrollable(box),
              "a box gets no keys and no clicks, and it does not scroll");
    lv_obj_t *button = emp_button_create(box, &(emp_button_desc_t){.text = "Save"});
    emp_check(button != NULL && emp_test_run(0) == EMP_OK, "the box contains a button");
    lv_area_t outside;
    lv_area_t inside;
    lv_obj_get_coords(box, &outside);
    lv_obj_get_coords(button, &inside);
    emp_check(outside.x1 == inside.x1 && outside.y1 == inside.y1 && outside.x2 == inside.x2 && outside.y2 == inside.y2,
              "a box has the size of its content, without a space or a border");
    lv_obj_delete(box);
}

static bool has_color(const lv_obj_t *widget, emp_color_t token)
{
    lv_color32_t color = {0};
    emp_check(emp_color_resolve(token, &color) == EMP_OK, "the theme has the color");
    return lv_color_eq(lv_obj_get_style_text_color(widget, LV_PART_MAIN), lv_color_make(color.red, color.green, color.blue));
}

static void check_text_color(void)
{
    static const emp_style_t primary = {.bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND};
    lv_obj_t *outer = add_box(emp_test_screen(), &(emp_box_desc_t){.style = &primary});
    const lv_obj_t *inner = emp_label_create(add_box(outer, NULL), &(emp_label_desc_t){.text = "Altitude"});
    const lv_obj_t *label = emp_label_create(add_box(emp_test_screen(), NULL), &(emp_label_desc_t){.text = "Speed"});
    emp_check(inner != NULL && label != NULL, "the boxes contain labels");
    emp_check(has_color(inner, (emp_color_t)EMP_PRIMARY_FOREGROUND) && has_color(label, (emp_color_t)EMP_FOREGROUND),
              "a text in a box has the color of the parent of the box");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK && emp_test_run(1000) == EMP_OK &&
                  has_color(inner, (emp_color_t)EMP_PRIMARY_FOREGROUND) && has_color(label, (emp_color_t)EMP_FOREGROUND),
              "the text follows the theme");
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK, "the app uses the default theme again");
    lv_obj_clean(emp_test_screen());
}

static void check_descriptor(void)
{
    static const emp_style_t wide = {.w = 50, .h = 10, .pad = 2};
    char name[] = "Filters";
    int user_data = 0;
    lv_obj_t *box =
        add_box(emp_test_screen(), &(emp_box_desc_t){.style = &wide, .accessible_name = name, .user_data = &user_data});
    name[0] = 'x';
    emp_check(lv_obj_get_width(box) == 200 && lv_obj_get_height(box) == 40 && lv_obj_get_content_width(box) == 184,
              "the style of the app sets the size and the space");
    emp_check(strcmp(emp_accessibility_name(box), "Filters") == 0 && emp_accessibility_role(box) == EMP_ROLE_NONE,
              "the box copies its name, and it has no role");
    lv_obj_delete(box);
}

static void count_click(lv_obj_t *button, void *user_data)
{
    (void)button;
    unsigned int *clicks = user_data;
    *clicks += 1U;
}

/* A row with an icon and a text in a button must not take the click. */
static void check_click(void)
{
    static const emp_style_t size = {.w = 20, .h = 5};
    unsigned int clicks = 0;
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){
                                                                .accessible_name = "Save",
                                                                .on_click = count_click,
                                                                .user_data = &clicks,
                                                            });
    emp_check(button != NULL, "the app creates a button");
    lv_obj_t *box = add_box(button, &(emp_box_desc_t){.style = &size});
    emp_check(emp_test_click(box) == EMP_OK && clicks == 1U, "a click on a box goes to the button around it");
    lv_obj_delete(button);
}

static void check_errors(void)
{
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    emp_check(emp_box_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a box needs a parent");
    emp_check(emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a wrong style is an error");
    emp_check(lv_obj_get_child_count(emp_test_screen()) == 0U, "after an error, there is no new widget");
}

int main(void)
{
    emp_check(emp_box_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_NOT_STARTED,
              "a box needs a running app");
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 640, .height = 480}) == EMP_OK, "the test app starts");
    check_defaults();
    check_text_color();
    check_descriptor();
    check_click();
    check_errors();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
