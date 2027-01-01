/* The table component. table_private.h describes its parts. */

#include "table_private.h"

#include <emp_internal/component_value.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <empennage/key.h>

#include <string.h>

static void release(void *data);

static const emp_component_type_t table_type = {
    .name = "table",
    .role = EMP_ROLE_TABLE,
    .focusable = true,
    .needs_name = true,
    .data_size = sizeof(emp_table_t),
    .create = lv_obj_create,
    .release = release,
};

/* --- Styles --- */

/* The header and the rows inherit the text fields, thus the style of the app can change them. The space at the bottom
 * keeps the last row away from the round corners. */
static const emp_style_t base_style = {
    .name = "table",
    .flow = EMP_COLUMN, .w = EMP_FULL, .h = 80, .pad_b = 1,
    .radius = EMP_RADIUS_MD, .border = 1, .border_color = EMP_BORDER, .transition = EMP_TRANSITION_COLORS,
    .text_color = EMP_FOREGROUND,
    .disabled = {.text_color = EMP_FOREGROUND, .text_color.opacity = 50},
};

static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "table sm", .text_size = EMP_TEXT_SM},
    [EMP_SIZE_MD] = {.name = "table md", .text_size = EMP_TEXT_SM},
    [EMP_SIZE_LG] = {.name = "table lg", .text_size = EMP_TEXT_BASE},
};

const emp_style_t emp_table_line_sizes[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "table line sm", .min_h = EMP_COMPONENT_HEIGHT_SM},
    [EMP_SIZE_MD] = {.name = "table line md", .min_h = EMP_COMPONENT_HEIGHT_MD},
    [EMP_SIZE_LG] = {.name = "table line lg", .min_h = EMP_COMPONENT_HEIGHT_LG},
};

static const emp_style_t header_style = {
    .name = "table header",
    .flow = EMP_ROW, .w = EMP_FULL, .h = EMP_FIT,
    .border = 1, .border_sides = EMP_SIDE_BOTTOM, .border_color = EMP_BORDER,
    .weight = EMP_WEIGHT_MEDIUM, .text_color = EMP_MUTED_FOREGROUND,
    .disabled = {.text_color = EMP_MUTED_FOREGROUND, .text_color.opacity = 50},
};

static const emp_style_t body_style = {.name = "table body", .w = EMP_FULL, .grow = 1};

static const emp_style_t scrollbar_style = {
    .name = "table scrollbar",
    .w = 1.5, .pad_r = 0.5, .pad_y = 0.5,
    .radius = EMP_RADIUS_FULL, .bg = EMP_MUTED_FOREGROUND, .bg.opacity = 50,
};

/* --- Events --- */

static void draw_header(lv_event_t *event)
{
    emp_table_t *table = lv_event_get_user_data(event);
    emp_table_draw_line(event, table, table->titles);
    if (table->warned) {
        return;
    }
    lv_area_t header;
    lv_obj_get_coords(table->header, &header);
    const uint32_t count = LV_MIN(table->column_count, lv_obj_get_child_count(table->header));
    for (uint32_t i = 0; i < count && !table->warned; i++) {
        lv_area_t column;
        lv_obj_get_content_coords(lv_obj_get_child(table->header, (int32_t)i), &column);
        table->warned = column.x2 > header.x2 || column.x1 > column.x2;
    }
    if (table->warned) {
        emp_log(EMP_LOG_WARNING, "The columns of a table are wider than the table, thus the user cannot see all of them.");
    }
}

static void report_content(lv_event_t *event)
{
    const emp_table_t *table = lv_event_get_user_data(event);
    lv_point_t *size = lv_event_get_self_size_info(event);
    size->y = LV_MAX(size->y, emp_table_content_height(table));
}

static void scroll(lv_event_t *event)
{
    emp_table_show_rows(lv_event_get_user_data(event), false);
}

static void change_size(lv_event_t *event)
{
    emp_table_fit_rows(lv_event_get_user_data(event), false);
}

/* The app disables or enables the table. Its other states are not states of the rows. */
static void change_state(lv_event_t *event)
{
    const emp_table_t *table = lv_event_get_user_data(event);
    const bool disabled = lv_obj_has_state(table->widget, LV_STATE_DISABLED);
    if (table->header != NULL) {
        lv_obj_set_state(table->header, LV_STATE_DISABLED, disabled);
    }
    const uint32_t count = table->body != NULL ? lv_obj_get_child_count(table->body) : 0U;
    for (uint32_t i = 0; i < count; i++) {
        lv_obj_set_state(lv_obj_get_child(table->body, (int32_t)i), LV_STATE_DISABLED, disabled);
    }
}

/* --- Keys --- */

/* Returns EMP_NO_INDEX for a key that does not select a row. */
static uint32_t row_for_key(const emp_table_t *table, uint32_t key)
{
    const uint32_t last = table->row_count - 1U;
    const int32_t height = table->body != NULL ? lv_obj_get_content_height(table->body) : 0;
    const uint32_t page = table->row_height > 0 ? (uint32_t)LV_MAX(height / table->row_height, 1) : 1U;
    uint32_t steps = 1;
    switch (key) {
    case LV_KEY_HOME:
        return 0;
    case LV_KEY_END:
        return last;
    case EMP_KEY_PAGE_UP:
    case EMP_KEY_PAGE_DOWN:
        steps = page;
        break;
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        break;
    default:
        return EMP_NO_INDEX;
    }
    if (table->selected == EMP_NO_INDEX) { /* The first row that is visible completely */
        const int32_t scroll = table->body != NULL ? LV_MAX(lv_obj_get_scroll_y(table->body), 0) : 0;
        const int32_t row_height = LV_MAX(table->row_height, 1);
        return LV_MIN((uint32_t)((scroll + row_height - 1) / row_height), last);
    }
    if (key == LV_KEY_UP || key == EMP_KEY_PAGE_UP) {
        return table->selected - LV_MIN(steps, table->selected);
    }
    return table->selected + LV_MIN(steps, last - table->selected);
}

static void handle_key(lv_event_t *event)
{
    emp_table_t *table = lv_event_get_user_data(event);
    const uint32_t row = table->row_count > 0U ? row_for_key(table, lv_event_get_key(event)) : EMP_NO_INDEX;
    if (row != EMP_NO_INDEX) {
        emp_table_scroll_to(table, row);
        emp_table_choose(table, row); /* The last step, because the app can delete the table. */
    }
}

/* --- Parts --- */

/* An app can delete the children of a component, for example with lv_obj_clean. */
static void forget_part(lv_event_t *event)
{
    lv_obj_t **part = lv_event_get_user_data(event);
    *part = NULL;
}

/* LVGL deletes the table before its parts. They must not write into the data after this function. */
static void release(void *data)
{
    const emp_table_t *table = data;
    if (table->header != NULL) {
        (void)lv_obj_remove_event_cb(table->header, forget_part); /* It is always there. */
    }
    if (table->body != NULL) {
        (void)lv_obj_remove_event_cb(table->body, forget_part);
    }
    emp_free(table->aligns);
    emp_free(table->titles);
    emp_free(table->slot_rows);
    emp_free(table->texts);
}

/* part is the member of the data. A part is not clickable, thus a click beside the rows gives the focus to the table. */
static emp_result_t add_part(emp_table_t *table, lv_obj_t **part, const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(table->widget);
    if (widget == NULL || lv_obj_add_event_cb(widget, forget_part, LV_EVENT_DELETE, part) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY; /* The caller deletes the table with its children. */
    }
    *part = widget;
    emp_component_make_part(widget);
    return emp_style_apply(widget, style);
}

static emp_result_t add_column(emp_table_t *table, uint32_t index, const emp_table_column_t *column)
{
    if (column->title != NULL) {
        char *title = &table->titles[(size_t)index * EMP_TABLE_TEXT_SIZE];
        for (size_t i = 0; i < EMP_TABLE_TEXT_SIZE - 1U && column->title[i] != '\0'; i++) {
            title[i] = column->title[i];
        }
        emp_table_clean_text(title);
    }
    table->aligns[index] = column->align;
    lv_obj_t *cell = lv_obj_create(table->header);
    if (cell == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(cell);
    lv_obj_set_clickable(cell, false);
    lv_obj_set_scrollable(cell, false);
    /* The widget only has the position and the width of the column. The header draws the title. */
    emp_style_t style = {.name = "table column", .h = 1, .pad_x = 3};
    if (column->width > 0.0f) {
        style.w = column->width;
    } else {
        style.grow = 1;
    }
    return emp_style_apply(cell, &style);
}

static emp_result_t add_header(emp_table_t *table, const emp_table_desc_t *desc)
{
    table->aligns = emp_alloc_zeroed(desc->column_count, sizeof(*table->aligns));
    table->titles = emp_alloc_zeroed(desc->column_count, EMP_TABLE_TEXT_SIZE);
    if (table->aligns == NULL || table->titles == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_result_t result = add_part(table, &table->header, &header_style);
    if (result == EMP_OK) {
        result = emp_style_apply(table->header, &emp_table_line_sizes[desc->size]);
    }
    for (uint32_t i = 0; i < desc->column_count && result == EMP_OK; i++) {
        result = add_column(table, i, &desc->columns[i]);
    }
    if (result != EMP_OK) {
        return result;
    }
    const bool added = lv_obj_add_event_cb(table->header, emp_table_report_line, LV_EVENT_GET_SELF_SIZE, table) != NULL &&
                       lv_obj_add_event_cb(table->header, draw_header, LV_EVENT_DRAW_POST, table) != NULL;
    return added ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}

static emp_result_t add_body(emp_table_t *table)
{
    emp_result_t result = add_part(table, &table->body, &body_style);
    if (result == EMP_OK) {
        result = emp_style_apply_part(table->body, LV_PART_SCROLLBAR, &scrollbar_style);
    }
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_set_scrollable(table->body, true);
    lv_obj_set_scroll_dir(table->body, LV_DIR_VER);
    const bool added = lv_obj_add_event_cb(table->body, report_content, LV_EVENT_GET_SELF_SIZE, table) != NULL &&
                       lv_obj_add_event_cb(table->body, scroll, LV_EVENT_SCROLL, table) != NULL &&
                       lv_obj_add_event_cb(table->body, change_size, LV_EVENT_SIZE_CHANGED, table) != NULL;
    /* The first row is always there, because the layout needs its height. */
    return added ? emp_table_add_rows(table, 1) : EMP_ERROR_OUT_OF_MEMORY;
}

/* --- Create --- */

static emp_result_t check_columns(const emp_table_desc_t *desc)
{
    if (desc->columns == NULL || desc->column_count == 0U) {
        emp_log(EMP_LOG_ERROR, "A table needs columns.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0; i < desc->column_count; i++) {
        const emp_table_column_t *column = &desc->columns[i];
        const bool align_ok = column->align == EMP_ALIGN_UNSET || column->align == EMP_START ||
                              column->align == EMP_CENTER || column->align == EMP_END;
        /* The special sizes, for example EMP_FIT, start at this value. The first part is false for "not a number". */
        const bool width_ok = column->width >= 0.0f && column->width < EMP_FRACTION(0, 1);
        if (!align_ok || !width_ok) {
            emp_log(EMP_LOG_ERROR, "Column %u of a table has a wrong value in the field %s.", (unsigned int)i,
                    align_ok ? "width" : "align");
            return EMP_ERROR_INVALID_ARGUMENT;
        }
    }
    return EMP_OK;
}

static emp_result_t check_row_count(uint32_t row_count)
{
    if (row_count <= (uint32_t)EMP_TABLE_ROWS_MAX) {
        return EMP_OK;
    }
    emp_log(EMP_LOG_ERROR, "A table cannot have %u rows. The limit is %d.", (unsigned int)row_count, EMP_TABLE_ROWS_MAX);
    return EMP_ERROR_LIMIT_REACHED;
}

static emp_result_t check(const lv_obj_t *parent, const emp_table_desc_t *desc)
{
    emp_result_t result = emp_component_check(&table_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&table_type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT);
    }
    if (result == EMP_OK) {
        result = emp_component_check_limit(&table_type, "column_count", desc->column_count, EMP_TABLE_COLUMNS_MAX);
    }
    if (result == EMP_OK) {
        result = check_columns(desc);
    }
    if (result == EMP_OK && desc->get_cell == NULL) {
        emp_log(EMP_LOG_ERROR, "A table needs the function get_cell.");
        result = EMP_ERROR_INVALID_ARGUMENT;
    }
    return result == EMP_OK ? check_row_count(desc->row_count) : result;
}

static emp_result_t set_up(lv_obj_t *widget, const emp_table_desc_t *desc)
{
    const emp_style_t *const styles[] = {&base_style, &size_styles[desc->size]};
    emp_table_t *table = emp_component_data(widget, &table_type);
    table->widget = widget;
    table->column_count = desc->column_count;
    table->row_count = desc->row_count;
    table->selected = EMP_NO_INDEX;
    table->pressed = EMP_NO_INDEX;
    table->size = desc->size;
    table->get_cell = desc->get_cell;
    table->on_select = desc->on_select;
    table->component.user_data = desc->user_data; /* get_cell needs it before emp_component_finish. */
    emp_result_t result = emp_component_set_styles(widget, &table_type, styles, 2, desc->style);
    if (result == EMP_OK) {
        result = add_header(table, desc);
    }
    if (result == EMP_OK) {
        result = add_body(table);
    }
    if (result != EMP_OK) {
        return result;
    }
    const bool added = lv_obj_add_event_cb(widget, handle_key, LV_EVENT_KEY, table) != NULL &&
                       lv_obj_add_event_cb(widget, change_state, LV_EVENT_STATE_CHANGED, table) != NULL;
    return added ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}

lv_obj_t *emp_table_create(lv_obj_t *parent, const emp_table_desc_t *desc)
{
    const emp_table_desc_t used = desc != NULL ? *desc : (emp_table_desc_t){0};
    const emp_result_t result = check(parent, &used);
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&table_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {.accessible_name = used.accessible_name, .user_data = used.user_data};
    return emp_component_finish(widget, &common, set_up(widget, &used));
}

/* --- Change --- */

emp_result_t emp_table_update(lv_obj_t *table, uint32_t row_count)
{
    emp_table_t *data = emp_component_data(table, &table_type);
    if (data == NULL) {
        return emp_component_data_error();
    }
    const emp_result_t result = check_row_count(row_count);
    if (result != EMP_OK) {
        return result;
    }
    data->row_count = row_count;
    if (data->selected != EMP_NO_INDEX && data->selected >= row_count) {
        data->selected = EMP_NO_INDEX;
    }
    if (data->body != NULL) {
        for (uint32_t i = 0; i < lv_obj_get_child_count(data->body); i++) {
            /* The largest height of a row depends on the number of rows. */
            lv_obj_mark_layout_as_dirty(lv_obj_get_child(data->body, (int32_t)i));
        }
        emp_table_fit_rows(data, true);
        (void)lv_obj_invalidate(data->body); /* the scrollbar */
    }
    return EMP_OK;
}

emp_result_t emp_table_set_selected(lv_obj_t *table, uint32_t row)
{
    emp_table_t *data = emp_component_data(table, &table_type);
    if (data == NULL) {
        return emp_component_data_error();
    }
    if (row != EMP_NO_INDEX && row >= data->row_count) {
        emp_log(EMP_LOG_ERROR, "A table with %u rows has no row %u.", (unsigned int)data->row_count, (unsigned int)row);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    emp_table_select(data, row);
    if (row != EMP_NO_INDEX) {
        emp_table_scroll_to(data, row);
    }
    return EMP_OK;
}

uint32_t emp_table_selected(const lv_obj_t *table)
{
    const emp_table_t *data = emp_component_data(table, &table_type);
    return data != NULL ? data->selected : EMP_NO_INDEX;
}

/* --- For the MCP server --- */

uint32_t emp_table_row_count(const lv_obj_t *table)
{
    const emp_table_t *data = emp_component_data(table, &table_type);
    return data != NULL ? data->row_count : 0U;
}
