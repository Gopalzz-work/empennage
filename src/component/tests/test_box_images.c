/* The focus ring of a child at the edge of a box, in both themes. Each box has the size of its content. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>

/* The areas of the boxes have a color, thus the image shows that the ring is outside of them. */
static const emp_style_t page_style = {.flow = EMP_COLUMN, .gap = 4, .pad = 4};
static const emp_style_t outer_style = {.flow = EMP_COLUMN, .gap = 3, .bg = EMP_MUTED};
static const emp_style_t row_style = {.flow = EMP_ROW, .items = EMP_CENTER, .gap = 3, .bg = EMP_SECONDARY};

static lv_obj_t *add_box(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *box = emp_box_create(parent, &(emp_box_desc_t){.style = style});
    emp_check(box != NULL, "the app creates a box");
    return box;
}

/* A row with a text and a button. The button touches the top, the bottom and the right edge of the row. */
static lv_obj_t *add_row(lv_obj_t *parent, const char *text)
{
    lv_obj_t *row = add_box(parent, &row_style);
    lv_obj_t *label = emp_label_create(row, &(emp_label_desc_t){.text = text});
    lv_obj_t *button = emp_button_create(row, &(emp_button_desc_t){.text = "Change"});
    emp_check(label != NULL && button != NULL, "the row has a text and a button");
    return button;
}

/* The keyboard moves the focus away and back. The second image is equal only if no part of the old ring stays. */
static void check_theme(const emp_theme_t *theme, const char *image)
{
    emp_check(emp_theme_set(theme) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the theme");
    emp_check_image(image);
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_run(1000) == EMP_OK &&
                  emp_test_key(LV_KEY_PREV, 0) == EMP_OK && emp_test_run(1000) == EMP_OK,
              "the focus moves to the next button and back");
    emp_check_image(image);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 240, .height = 176}) == EMP_OK, "the test app starts");
    emp_check(emp_style_apply(emp_test_screen(), &page_style) == EMP_OK, "the screen has a layout");
    lv_obj_t *outer = add_box(emp_test_screen(), &outer_style);
    lv_obj_t *button = add_row(outer, "Altitude");
    (void)add_row(outer, "Speed");
    /* Two boxes at the same edge, and the state shows a second ring. It touches all sides of its box. */
    lv_obj_t *single = emp_button_create(add_box(add_box(emp_test_screen(), NULL), NULL),
                                         &(emp_button_desc_t){.text = "Save", .variant = EMP_BUTTON_OUTLINE});
    emp_check(single != NULL, "the app creates a button in two boxes");
    lv_obj_add_state(single, (lv_state_t)(LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY));
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && lv_obj_has_state(button, LV_STATE_FOCUS_KEY),
              "Tab gives the focus to the first button");
    check_theme(&emp_theme_light, "box_light");
    check_theme(&emp_theme_dark, "box_dark");
    emp_check(emp_test_set_scale(1.5f) == EMP_OK, "the user moves the window to a different monitor");
    check_theme(&emp_theme_light, "box_scaled");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
