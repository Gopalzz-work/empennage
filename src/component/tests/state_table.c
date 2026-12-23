#include "state_table.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <stdio.h>

enum {
    MARGIN = 16,
    NAME_WIDTH = 88,
    HEADER_HEIGHT = 32
};

typedef struct column {
    const char *name;
    emp_size_t size;
    lv_state_t states;
} column_t;

/* LV_STATE_FOCUS_KEY is the focus from the keyboard, which shows the ring. The mouse can be above only one widget, thus
 * the table sets the states itself. */
static const column_t columns[] = {
    {"default", EMP_SIZE_MD, LV_STATE_DEFAULT},
    {"hover", EMP_SIZE_MD, LV_STATE_HOVERED},
    {"focus", EMP_SIZE_MD, (lv_state_t)(LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY)},
    {"pressed", EMP_SIZE_MD, (lv_state_t)(LV_STATE_HOVERED | LV_STATE_PRESSED)},
    {"disabled", EMP_SIZE_MD, LV_STATE_DISABLED},
    {"small", EMP_SIZE_SM, LV_STATE_DEFAULT},
    {"large", EMP_SIZE_LG, LV_STATE_DEFAULT},
};

enum { COLUMN_COUNT = sizeof(columns) / sizeof(columns[0]) };

static void add_name(const char *text, int32_t x, int32_t y)
{
    static const emp_style_t style = {.text_size = EMP_TEXT_XS, .text_color = EMP_MUTED_FOREGROUND};
    lv_obj_t *label = lv_label_create(emp_test_screen());
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    emp_check(emp_style_apply(label, &style) == EMP_OK, "the name accepts the style");
}

static void add_row(const state_table_t *table, size_t row)
{
    const int32_t y = MARGIN + HEADER_HEIGHT + (int32_t)row * table->row_height;
    add_name(table->rows[row], MARGIN, y);
    for (size_t i = 0; i < COLUMN_COUNT; i++) {
        const bool disabled = columns[i].states == LV_STATE_DISABLED;
        lv_obj_t *widget = table->create(emp_test_screen(), row, columns[i].size, disabled);
        emp_check(widget != NULL, "the table creates a component");
        if (widget != NULL) {
            lv_obj_set_pos(widget, MARGIN + NAME_WIDTH + (int32_t)i * table->column_width, y);
            lv_obj_add_state(widget, columns[i].states);
        }
    }
}

static void check_theme(const state_table_t *table, const emp_theme_t *theme)
{
    char name[64];
    const int length = snprintf(name, sizeof(name), "%s_%s", table->name, theme->name);
    emp_check(length > 0 && (size_t)length < sizeof(name), "the name of the image is short");
    /* Transitions are at their end after this time. */
    emp_check(emp_theme_set(theme) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the theme");
    emp_check_image(name);
}

void check_state_table(const state_table_t *table)
{
    const emp_test_desc_t desc = {
        .width = 2 * MARGIN + NAME_WIDTH + COLUMN_COUNT * table->column_width,
        .height = 2 * MARGIN + HEADER_HEIGHT + (int32_t)table->row_count * table->row_height,
    };
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    for (size_t i = 0; i < COLUMN_COUNT; i++) {
        add_name(columns[i].name, MARGIN + NAME_WIDTH + (int32_t)i * table->column_width, MARGIN);
    }
    for (size_t row = 0; row < table->row_count; row++) {
        add_row(table, row);
    }
    check_theme(table, &emp_theme_light);
    check_theme(table, &emp_theme_dark);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}
