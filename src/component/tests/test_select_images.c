/* Golden images of the select in both themes: a table of the closed states, and the open list below and above. */

#include "select_app.h"
#include "state_table.h"

#include <stdio.h>

typedef enum row {
    TEXT,
    PLACEHOLDER,
    LONG_TEXT,
    ROW_COUNT
} row_t;

static const char *const rows[ROW_COUNT] = {
    [TEXT] = "text", [PLACEHOLDER] = "placeholder", [LONG_TEXT] = "long text"};

static lv_obj_t *create(lv_obj_t *parent, size_t row, emp_size_t size, bool disabled)
{
    static const emp_style_t style = {.w = 28};
    static const char *const items[] = {"Hamburg", "Garmisch-Partenkirchen"};
    lv_obj_t *select = emp_select_create(parent, &(emp_select_desc_t){
                                                     .items = items,
                                                     .item_count = 2,
                                                     .selected = row == LONG_TEXT ? 1U : 0U,
                                                     .placeholder = row == PLACEHOLDER ? "City" : NULL,
                                                     .size = size,
                                                     .disabled = disabled,
                                                     .style = &style,
                                                 });
    if (select != NULL) {
        lv_group_remove_obj(select); /* Only the table gives the focus. */
    }
    return select;
}

/* --- The open list --- */

static void check_themes(const char *name)
{
    static const emp_theme_t *const themes[] = {&emp_theme_light, &emp_theme_dark};
    for (size_t i = 0; i < sizeof(themes) / sizeof(themes[0]); i++) {
        char image[64];
        const int length = snprintf(image, sizeof(image), "select_%s_%s", name, themes[i]->name);
        emp_check(length > 0 && (size_t)length < sizeof(image), "the name of the image is short");
        /* Transitions are at their end after this time. */
        emp_check(emp_theme_set(themes[i]) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the theme");
        emp_check_image(image);
    }
}

static void move_to(const char *text)
{
    lv_area_t place;
    emp_check(emp_test_run(0) == EMP_OK && select_app_row(text) != NULL, "the item is visible");
    lv_obj_get_coords(select_app_row(text), &place);
    emp_check(emp_test_mouse_move((float)place.x1 + 100, (float)place.y1 + 12) == EMP_OK, "the mouse moves to an item");
}

/* The list scrolls. One item is selected, one has the ring, and the mouse is above a third one. The second select is
 * closed, thus the image shows the difference. */
static void check_below(void)
{
    select_app_t app = {0};
    lv_obj_t *select = select_app_add(emp_test_screen(), &app, 2);
    lv_obj_t *closed = select_app_add(emp_test_screen(), &app, 1);
    lv_obj_set_pos(select, 16, 16);
    lv_obj_set_pos(closed, 232, 16);
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK, "the user opens the list");
    select_app_key(LV_KEY_DOWN);
    select_app_key(LV_KEY_DOWN);
    move_to("Essen");
    check_themes("open");
    select_app_key(LV_KEY_ESC);
    lv_obj_clean(emp_test_screen());
}

/* The large size at the bottom of the window. The user holds the mouse button on an item, and one text is too long. */
static void check_above(void)
{
    static const emp_style_t style = {.w = 50};
    static const char *const items[] = {"Berlin", "Garmisch-Partenkirchen, Bavaria", "Hamburg"};
    lv_obj_t *select = emp_select_create(emp_test_screen(), &(emp_select_desc_t){.items = items,
                                                                                 .item_count = 3,
                                                                                 .placeholder = "City",
                                                                                 .size = EMP_SIZE_LG,
                                                                                 .style = &style});
    emp_check(select != NULL, "the app creates a select");
    lv_obj_set_pos(select, 16, 300);
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK, "the user opens the list");
    move_to("Hamburg");
    emp_check(emp_test_mouse_button(true) == EMP_OK, "the user holds the button");
    check_themes("open_above");
}

int main(void)
{
    check_state_table(&(state_table_t){
        .name = "select",
        .rows = rows,
        .row_count = ROW_COUNT,
        .column_width = 128,
        .row_height = 56,
        .create = create,
    });
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 448, .height = 400}) == EMP_OK, "the test app starts");
    check_below();
    check_above();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
