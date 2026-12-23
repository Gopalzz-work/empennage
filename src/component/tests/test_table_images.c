/* Golden images of the table in both themes, and the text of the cells. */

#include "table_app.h"

#include <empennage/testkit.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum { WIDTH = 640, HEIGHT = 560 };

/* The row with a special state. Without a sample, the table shows the four states of row_names. */
typedef struct sample {
    uint32_t row;
    const char *name;
} sample_t;

static const char *const row_names[] = {"default", "hover", "pressed", "selected"};

/* The names of the states and texts that fit, do not fit, and are empty */
static void show_state(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    static const char *const notes[] = {"On time", "The gate changed, wait there", ""};
    (void)table;
    const sample_t *sample = user_data;
    const char *name = "default";
    if (sample == NULL) {
        name = row_names[row % 4U];
    } else if (sample->row == row) {
        name = sample->name;
    }
    const int length = column == 0U   ? snprintf(text, size, "%s", name)
                       : column == 1U ? snprintf(text, size, "%s", notes[row % 3U])
                                      : snprintf(text, size, "%u", (unsigned int)(row * row * 137U));
    emp_check(length >= 0 && (size_t)length < size, "the cell has space for the text");
}

static const emp_table_column_t columns[] = {
    {.title = "State", .width = 26},
    {.title = "Note", .align = EMP_CENTER},
    {.title = "Feet", .width = 20, .align = EMP_END},
};

static lv_obj_t *add_table(emp_size_t size, uint32_t row_count, int32_t x, int32_t y, float height, sample_t *sample)
{
    const emp_style_t style = {.w = 74, .h = height, .left = (float)x / 4.0f, .top = (float)y / 4.0f};
    lv_obj_t *table = emp_table_create(emp_test_screen(), &(emp_table_desc_t){.columns = columns, .column_count = 3,
                                                                             .row_count = row_count, .size = size,
                                                                             .get_cell = show_state, .style = &style,
                                                                             .accessible_name = "States",
                                                                             .user_data = sample});
    emp_check(table != NULL && emp_test_run(0) == EMP_OK, "the app shows a table");
    return table;
}

static void add_state(const lv_obj_t *table, int32_t row, lv_state_t states)
{
    lv_obj_add_state(lv_obj_get_child(table_app_body(table), row), states);
}

/* Left: a table with the keyboard focus, whose rows have the states. The table shows one selected row, thus a second
 * table shows a selected row with the mouse, and a third one is disabled. */
static void check_states(void)
{
    const lv_state_t pressed = (lv_state_t)(LV_STATE_HOVERED | LV_STATE_PRESSED);
    lv_obj_t *table = add_table(EMP_SIZE_MD, 4, 16, 16, 62, NULL);
    add_state(table, 1, LV_STATE_HOVERED);
    add_state(table, 2, pressed);
    emp_check(emp_table_set_selected(table, 3) == EMP_OK, "the app selects a row");
    lv_obj_add_state(table, (lv_state_t)(LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY));

    sample_t hover_sample = {4, "sel. hover"};
    lv_obj_t *hover = add_table(EMP_SIZE_SM, 20, 328, 16, 62, &hover_sample);
    emp_check(emp_table_set_selected(hover, 4) == EMP_OK, "the app selects a row");
    add_state(hover, 4, LV_STATE_HOVERED);

    sample_t press_sample = {5, "sel. press"};
    lv_obj_t *press = add_table(EMP_SIZE_LG, 20, 16, 288, 64, &press_sample);
    emp_check(emp_table_set_selected(press, 5) == EMP_OK && emp_test_run(0) == EMP_OK, "the app selects a row");
    for (int32_t i = 0; i < (int32_t)lv_obj_get_child_count(table_app_body(press)); i++) {
        const lv_obj_t *row = lv_obj_get_child(table_app_body(press), i);
        if (!lv_obj_is_hidden(lv_obj_get_child(row, 0))) {
            add_state(press, i, pressed);
        }
    }

    sample_t disabled_sample = {3, "selected"};
    lv_obj_t *disabled = add_table(EMP_SIZE_MD, 4, 328, 288, 64, &disabled_sample);
    emp_check(emp_table_set_selected(disabled, 3) == EMP_OK, "the app selects a row");
    lv_obj_set_state(disabled, LV_STATE_DISABLED, true);

    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the light theme");
    emp_check_image("table_light");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the dark theme");
    emp_check_image("table_dark");
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK, "the app shows the light theme again");
    lv_obj_clean(emp_test_screen());
}

/* --- Texts of the app --- */

/* Each row has wrong text in the first column and the expected text in the second column. */
static void write_wrong_text(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    static const struct {
        const char *wrong;
        const char *expected;
    } texts[] = {
        {"a\x80z", "az"},                 /* a byte that cannot be the first one */
        {"a\xE2\x82", "a"},               /* The last character is not complete, as after snprintf. */
        {"a\xC0\xAFz", "az"},             /* too many bytes for the character */
        {"a\xED\xA0\x80z", "az"},         /* a surrogate */
        {"\xFF\xFE", ""},                 /* no valid bytes */
        {"one\ntwo\tthree\r", "one two three "},
        {"Gr\xC3\xBC\xC3\x9F \xE2\x82\xAC", "Gr\xC3\xBC\xC3\x9F \xE2\x82\xAC"},
    };
    (void)table;
    (void)user_data;
    if (row < sizeof(texts) / sizeof(texts[0])) {
        const char *source = column == 0U ? texts[row].wrong : texts[row].expected;
        (void)memcpy(text, source, strlen(source)); /* without the terminator */
    } else {
        (void)memset(text, column == 0U ? 'W' : 0, size); /* The text fills all bytes and has no terminator. */
    }
}

/* The two columns must look equal, except for the last row. */
static void check_wrong_text(void)
{
    static const emp_table_column_t text_columns[] = {{.title = "Wrong\xFF\n", .width = 50}, {.title = "Expected"}};
    static const emp_style_t style = {.w = 100, .h = 84};
    const lv_obj_t *table = emp_table_create(
        emp_test_screen(), &(emp_table_desc_t){.columns = text_columns, .column_count = 2, .row_count = 8,
                                               .get_cell = write_wrong_text, .style = &style, .accessible_name = "T"});
    emp_check(table != NULL && emp_test_run(0) == EMP_OK, "a wrong text causes no error");
    emp_check_image("table_texts");
    lv_obj_clean(emp_test_screen());
}

/* --- The header --- */

static void check_scrolled(void)
{
    static const emp_style_t style = {.w = 100, .h = 40, .weight = EMP_WEIGHT_BOLD, .text_color = EMP_DANGER};
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 100, &style, NULL);
    lv_obj_scroll_to_y(table_app_body(table), 100, LV_ANIM_OFF);
    emp_check(emp_test_run(0) == EMP_OK, "the table scrolls");
    emp_check_image("table_scrolled");
    lv_obj_clean(emp_test_screen());
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    check_states();
    emp_check(emp_test_resize(420, 340) == EMP_OK, "the window is smaller");
    check_wrong_text();
    emp_check(emp_test_resize(420, 180) == EMP_OK, "the window is smaller");
    check_scrolled();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
