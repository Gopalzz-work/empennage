/* Golden images of a text input in both themes: a table of its states, and a second image that shows the cursor, the
 * selection, a long text and the alignment. */

#include "state_table.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <stdio.h>

typedef enum row {
    TEXT,
    PLACEHOLDER,
    READ_ONLY,
    ERROR_TEXT,
    ERROR_PLACEHOLDER,
    ROW_COUNT
} row_t;

static const char *const rows[ROW_COUNT] = {
    [TEXT] = "text",
    [PLACEHOLDER] = "placeholder",
    [READ_ONLY] = "read-only",
    [ERROR_TEXT] = "error",
    [ERROR_PLACEHOLDER] = "error, empty",
};

static const emp_style_t table_style = {.w = 28};

static lv_obj_t *create(lv_obj_t *parent, size_t row, emp_size_t size, bool disabled)
{
    const bool is_empty = row == PLACEHOLDER || row == ERROR_PLACEHOLDER;
    lv_obj_t *input = emp_text_input_create(parent, &(emp_text_input_desc_t){
                                                        .text = is_empty ? NULL : "Hamburg",
                                                        .placeholder = "City",
                                                        .size = size,
                                                        .read_only = row == READ_ONLY,
                                                        .error = row == ERROR_TEXT || row == ERROR_PLACEHOLDER,
                                                        .disabled = disabled,
                                                        .style = &table_style,
                                                    });
    if (input != NULL) {
        lv_group_remove_obj(input); /* Only the table gives the focus. */
    }
    return input;
}

/* --- The cursor and the selection --- */

static lv_obj_t *add_input(const emp_text_input_desc_t *desc, int32_t y)
{
    lv_obj_t *input = emp_text_input_create(emp_test_screen(), desc);
    emp_check(input != NULL, "the app creates a text input");
    lv_obj_set_pos(input, 16, y);
    return input;
}

/* The first text input has the focus. The others show the alignment. */
static void check_focused(const char *name, const char *text, bool select)
{
    static const emp_style_t left = {.w = 40};
    static const emp_style_t right = {.w = 40, .text_align = EMP_TEXT_RIGHT};
    static const emp_style_t center = {.w = 40, .text_align = EMP_TEXT_CENTER};
    static const emp_theme_t *const themes[] = {&emp_theme_light, &emp_theme_dark};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 192, .height = 160}) == EMP_OK, "the test app starts");
    lv_obj_t *input = add_input(&(emp_text_input_desc_t){.text = text, .placeholder = "City", .style = &left}, 16);
    (void)add_input(&(emp_text_input_desc_t){.text = "42", .style = &right, .accessible_name = "Number"}, 64);
    (void)add_input(&(emp_text_input_desc_t){.placeholder = "Name", .style = &center}, 112);
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(input) == EMP_OK && emp_test_mouse_move(1, 1) == EMP_OK,
              "the user clicks the text input");
    for (size_t i = 0; i < sizeof(themes) / sizeof(themes[0]); i++) {
        char image[64];
        const int length = snprintf(image, sizeof(image), "text_input_%s_%s", name, themes[i]->name);
        emp_check(length > 0 && (size_t)length < sizeof(image), "the name of the image is short");
        /* A key makes the cursor visible immediately. */
        emp_check(emp_theme_set(themes[i]) == EMP_OK && emp_test_run(1000) == EMP_OK &&
                      emp_test_key(LV_KEY_END, 0) == EMP_OK,
                  "the app shows the theme");
        for (int step = 0; select && step < 4; step++) {
            emp_check(emp_test_key(LV_KEY_LEFT, EMP_MODIFIER_SHIFT) == EMP_OK, "the user selects a character");
        }
        emp_check_image(image);
    }
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    check_state_table(&(state_table_t){
        .name = "text_input",
        .rows = rows,
        .row_count = ROW_COUNT,
        .column_width = 128,
        .row_height = 56,
        .create = create,
    });
    check_focused("cursor", "A long text that starts outside of the view", false);
    check_focused("selection", "Hamburg", true);
    check_focused("empty", NULL, false);
    return emp_check_exit_code();
}
