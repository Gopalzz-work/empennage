#include "gallery.h"
#include "gallery_tools.h"

#include <stdio.h>

typedef struct sample {
    const char *caption;
    emp_size_t size;
    lv_state_t states;
} sample_t;

/* The table with the focus is a picture of the state: the Tab key also reaches it, and it then works as the others. */
static const sample_t samples[] = {
    {"Medium", EMP_SIZE_MD, LV_STATE_DEFAULT},
    {"Small", EMP_SIZE_SM, LV_STATE_DEFAULT},
    {"Large", EMP_SIZE_LG, LV_STATE_DEFAULT},
    {"Focus", EMP_SIZE_MD, (lv_state_t)(LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY)},
    {"Disabled", EMP_SIZE_MD, LV_STATE_DISABLED},
};

static void write_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    (void)table;
    (void)user_data;
    if (column == 0U) {
        (void)snprintf(text, size, "WP%04u", (unsigned int)row + 1U); /* The table cuts a long text. */
    } else {
        (void)snprintf(text, size, "%u", 1000U + (unsigned int)(row * 700U % 9000U));
    }
}

static bool build(lv_obj_t *page)
{
    static const emp_table_column_t columns[] = {{.title = "Waypoint"}, {.title = "Feet", .align = EMP_END}};
    static const emp_style_t style = {.w = 60, .h = 48};
    lv_obj_t *section = gallery_add_section(page, "Sizes and states");
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        lv_obj_t *table = emp_table_create(gallery_add_cell(section, samples[i].caption),
                                           &(emp_table_desc_t){.columns = columns, .column_count = 2, .row_count = 1000,
                                                               .size = samples[i].size, .get_cell = write_cell,
                                                               .style = &style, .accessible_name = "Waypoints"});
        if (table == NULL || emp_table_set_selected(table, 1) != EMP_OK) {
            return false;
        }
        lv_obj_add_state(table, samples[i].states);
    }
    return true;
}

const gallery_page_t gallery_page_table = {
    .name = "table",
    .title = "Table",
    .text = "Each table has 1000 rows, and the second one is selected. The arrow keys select a row. Only the visible rows "
            "exist as widgets, thus the page shows no fixed hover state: move the mouse over a row, or press it.",
    .build = build,
};
