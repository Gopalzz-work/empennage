/* The rows of a table. Only the visible rows have widgets. When the user scrolls, a widget that leaves the visible area gets
 * the content of a row that enters it. */

#include "table_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/style.h>

#include <string.h>

/* LVGL has special values above LV_COORD_MAX, which is 536,870,911. This limit is smaller, because the position of the
 * table in its window is a part of the coordinates also. With EMP_TABLE_ROWS_MAX rows, a row can have 500 display pixels.
 * The highest row of the built-in styles has 352: 44 logical pixels at a display scale of 8. */
enum { CONTENT_HEIGHT_MAX = 500000000 };

/* A widget changes its row while the user scrolls, thus a transition would show the color of a different row. */
static const emp_style_t row_style = {
    .name = "table row",
    .w = EMP_FULL, .h = EMP_FIT, .transition = EMP_TRANSITION_NONE,
    .border = 1, .border_sides = EMP_SIDE_BOTTOM, .border_color = EMP_BORDER,
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5},
    .pressed = {.bg = EMP_ACCENT, .bg.mix = 15},
    .disabled = {.bg = EMP_TRANSPARENT, .border_color = EMP_BORDER},
};

/* Each row has a mark, and only the mark of the selected row is visible. Thus a change of the selection needs no memory. */
static const emp_style_t mark_style = {
    .name = "table selection",
    .w = EMP_FULL, .h = EMP_FULL, .transition = EMP_TRANSITION_NONE,
    .bg = EMP_SELECTION, .border = 3, .border_sides = EMP_SIDE_LEFT, .border_color = EMP_PRIMARY,
    .hover = {.bg = EMP_SELECTION, .bg.mix = 5},
    .pressed = {.bg = EMP_SELECTION, .bg.mix = 15},
    .disabled = {.bg = EMP_SELECTION, .bg.opacity = 50, .border_color = EMP_PRIMARY, .border_color.opacity = 50},
};

/* --- Slots --- */

static char *slot_texts(const emp_table_t *table, uint32_t slot)
{
    return &table->texts[(size_t)slot * table->column_count * EMP_TABLE_TEXT_SIZE];
}

/* The number of slots that have a widget. The app can delete widgets. */
static uint32_t widget_count(const emp_table_t *table)
{
    return LV_MIN(table->slot_count, lv_obj_get_child_count(table->body));
}

/* Returns the row that the widget shows, or EMP_NO_INDEX. */
static uint32_t row_of(const emp_table_t *table, const lv_obj_t *widget)
{
    const int32_t slot = lv_obj_get_index(widget);
    return slot >= 0 && (uint32_t)slot < table->slot_count ? table->slot_rows[slot] : EMP_NO_INDEX;
}

static emp_result_t add_slots(emp_table_t *table, uint32_t count)
{
    const size_t texts_size = (size_t)table->column_count * EMP_TABLE_TEXT_SIZE;
    if (count <= table->slot_count) {
        return EMP_OK;
    }
    if (count > SIZE_MAX / texts_size) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    uint32_t *rows = emp_realloc(table->slot_rows, count * sizeof(*rows));
    if (rows == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    table->slot_rows = rows;
    char *texts = emp_realloc(table->texts, count * texts_size);
    if (texts == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    table->texts = texts;
    for (uint32_t i = table->slot_count; i < count; i++) {
        rows[i] = EMP_NO_INDEX;
    }
    table->slot_count = count;
    return EMP_OK;
}

/* --- Events of a row widget --- */

static void draw_row(lv_event_t *event)
{
    const emp_table_t *table = lv_event_get_user_data(event);
    const lv_obj_t *widget = lv_event_get_current_target_obj(event);
    if (row_of(table, widget) != EMP_NO_INDEX) {
        emp_table_draw_line(event, table, slot_texts(table, (uint32_t)lv_obj_get_index(widget)));
    }
}

/* The focus belongs to the table, not to the row. */
static void press_row(lv_event_t *event)
{
    emp_table_t *table = lv_event_get_user_data(event);
    table->pressed = row_of(table, lv_event_get_current_target_obj(event));
    lv_group_focus_obj(table->widget); /* A callback of the app can delete the table, thus this is the last step. */
}

static void click_row(lv_event_t *event)
{
    emp_table_t *table = lv_event_get_user_data(event);
    const uint32_t row = row_of(table, lv_event_get_current_target_obj(event));
    if (row != EMP_NO_INDEX && row == table->pressed) {
        emp_table_choose(table, row); /* The last step, because the app can delete the table. */
    }
}

/* The font, the display scale or the theme changed. */
static void change_row_size(lv_event_t *event)
{
    emp_table_t *table = lv_event_get_user_data(event);
    const int32_t height = lv_obj_get_height(lv_event_get_current_target_obj(event));
    if (LV_MIN(height, emp_table_row_height_max(table)) != table->row_height) {
        emp_table_fit_rows(table, false);
    }
}

/* --- Row widgets --- */

static emp_result_t add_mark(lv_obj_t *row)
{
    lv_obj_t *mark = lv_obj_create(row);
    if (mark == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(mark);
    lv_obj_set_clickable(mark, false);
    lv_obj_set_scrollable(mark, false);
    lv_obj_set_hidden(mark, true);
    return emp_style_apply(mark, &mark_style);
}

static emp_result_t set_up_row(emp_table_t *table, lv_obj_t *row)
{
    static const struct {
        lv_event_code_t code;
        lv_event_cb_t callback;
    } events[] = {
        {LV_EVENT_GET_SELF_SIZE, emp_table_report_line},
        {LV_EVENT_SIZE_CHANGED, change_row_size},
        {LV_EVENT_DRAW_POST, draw_row}, /* after the mark */
        {LV_EVENT_PRESSED, press_row},
        {LV_EVENT_CLICKED, click_row},
    };
    lv_obj_remove_style_all(row);
    lv_obj_set_scrollable(row, false);
    lv_obj_set_click_focusable(row, false);
    lv_obj_set_press_lock(row, false);
    lv_obj_set_state_trickle(row, true); /* The mark shows the states of the row. */
    lv_obj_set_hidden(row, true);
    for (size_t i = 0; i < sizeof(events) / sizeof(events[0]); i++) {
        if (lv_obj_add_event_cb(row, events[i].callback, events[i].code, table) == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
    }
    const emp_style_t *const styles[] = {&row_style, &emp_table_line_sizes[table->size]};
    const emp_result_t result = emp_style_apply_list(row, styles, 2);
    return result == EMP_OK ? add_mark(row) : result;
}

emp_result_t emp_table_add_rows(emp_table_t *table, uint32_t count)
{
    emp_result_t result = add_slots(table, count);
    for (uint32_t i = lv_obj_get_child_count(table->body); i < count && result == EMP_OK; i++) {
        lv_obj_t *row = lv_obj_create(table->body);
        if (row == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
        table->slot_rows[i] = EMP_NO_INDEX;
        result = set_up_row(table, row);
        if (result != EMP_OK) {
            lv_obj_delete(row);
            return result;
        }
        lv_obj_set_state(row, LV_STATE_DISABLED, lv_obj_has_state(table->widget, LV_STATE_DISABLED));
    }
    return result;
}

/* --- Heights --- */

int32_t emp_table_row_height_max(const emp_table_t *table)
{
    return CONTENT_HEIGHT_MAX / (int32_t)LV_MAX(table->row_count, 1U);
}

int32_t emp_table_content_height(const emp_table_t *table)
{
    return (int32_t)table->row_count * table->row_height; /* emp_table_row_height_max limits the result. */
}

/* Returns false before the first layout, and if the app deleted the rows. */
static bool read_row_height(emp_table_t *table)
{
    const lv_obj_t *row = lv_obj_get_child(table->body, 0);
    const int32_t height = row != NULL ? lv_obj_get_height(row) : 0;
    table->row_height = LV_MIN(height > 0 ? height : table->row_height, emp_table_row_height_max(table));
    return height > 0;
}

/* The rows that can be visible at the same time. The first and the last one can be visible in part. */
static uint32_t needed_rows(const emp_table_t *table)
{
    const int32_t height = lv_obj_get_content_height(table->body);
    const uint32_t full_rows = height > 0 ? (uint32_t)(height / table->row_height) : 0U;
    return LV_MIN(table->row_count, full_rows + 2U);
}

void emp_table_fit_rows(emp_table_t *table, bool reload)
{
    const int32_t old_height = table->row_height;
    if (table->body == NULL || !read_row_height(table)) {
        return;
    }
    if (emp_table_add_rows(table, needed_rows(table)) != EMP_OK) {
        emp_log(EMP_LOG_ERROR, "There is no memory for all visible rows of a table.");
    }
    const int32_t scroll = LV_MAX(lv_obj_get_scroll_y(table->body), 0);
    const int64_t same_row = old_height > 0 ? (int64_t)scroll * table->row_height / old_height : scroll;
    const int32_t end = LV_MAX(emp_table_content_height(table) - lv_obj_get_content_height(table->body), 0);
    if (LV_MIN(same_row, end) != scroll) {
        lv_obj_scroll_to_y(table->body, (int32_t)LV_MIN(same_row, end), LV_ANIM_OFF);
    }
    emp_table_show_rows(table, reload);
}

/* --- Content --- */

static void read_cells(const emp_table_t *table, uint32_t slot, uint32_t row)
{
    char *text = slot_texts(table, slot);
    for (uint32_t i = 0; i < table->column_count; i++) {
        /* The app can write a text without a terminator, or no text. */
        (void)memset(text, 0, EMP_TABLE_TEXT_SIZE);
        table->get_cell(table->widget, row, i, text, EMP_TABLE_TEXT_SIZE, table->component.user_data);
        emp_table_clean_text(text);
        text += EMP_TABLE_TEXT_SIZE;
    }
}

static void show_mark(const emp_table_t *table, uint32_t slot)
{
    lv_obj_t *mark = lv_obj_get_child(lv_obj_get_child(table->body, (int32_t)slot), 0);
    const uint32_t row = table->slot_rows[slot];
    if (mark != NULL) {
        lv_obj_set_hidden(mark, row == EMP_NO_INDEX || row != table->selected);
    }
}

/* row is EMP_NO_INDEX for a widget that shows no row. */
static void show_row(emp_table_t *table, uint32_t slot, uint32_t row, bool reload)
{
    lv_obj_t *widget = lv_obj_get_child(table->body, (int32_t)slot);
    const bool is_new = table->slot_rows[slot] != row;
    if (is_new) {
        table->slot_rows[slot] = row;
        lv_obj_set_hidden(widget, row == EMP_NO_INDEX);
        /* The mouse was above the old row. */
        lv_obj_remove_state(widget, (lv_state_t)(LV_STATE_HOVERED | LV_STATE_PRESSED));
    }
    if (row != EMP_NO_INDEX) {
        lv_obj_set_y(widget, (int32_t)row * table->row_height);
        if (is_new || reload) {
            read_cells(table, slot, row);
            (void)lv_obj_invalidate(widget);
        }
    }
    show_mark(table, slot);
}

void emp_table_show_rows(emp_table_t *table, bool reload)
{
    if (table->body == NULL || table->row_height == 0) {
        return;
    }
    const uint32_t count = widget_count(table);
    const uint32_t used = LV_MIN(needed_rows(table), count);
    const uint32_t first = (uint32_t)(LV_MAX(lv_obj_get_scroll_y(table->body), 0) / table->row_height);
    for (uint32_t i = 0; i < used; i++) {
        /* A row keeps its widget while it is visible, thus only a row that enters the visible area calls get_cell. */
        const uint32_t row = first + i;
        show_row(table, row % used, row < table->row_count ? row : EMP_NO_INDEX, reload);
    }
    for (uint32_t i = used; i < count; i++) {
        show_row(table, i, EMP_NO_INDEX, false);
    }
}

/* --- Selection --- */

void emp_table_select(emp_table_t *table, uint32_t row)
{
    table->selected = row;
    const uint32_t count = table->body != NULL ? widget_count(table) : 0U;
    for (uint32_t i = 0; i < count; i++) {
        show_mark(table, i);
    }
}

void emp_table_scroll_to(const emp_table_t *table, uint32_t row)
{
    if (table->body == NULL) {
        return;
    }
    lv_obj_update_layout(table->body);
    const int32_t height = lv_obj_get_content_height(table->body);
    const int32_t scroll = lv_obj_get_scroll_y(table->body);
    const int32_t top = (int32_t)row * table->row_height;
    const int32_t bottom = top + table->row_height;
    if (top < scroll || table->row_height > height) {
        lv_obj_scroll_to_y(table->body, top, LV_ANIM_OFF);
    } else if (bottom > scroll + height) {
        lv_obj_scroll_to_y(table->body, bottom - height, LV_ANIM_OFF);
    }
}

void emp_table_choose(emp_table_t *table, uint32_t row)
{
    if (row == table->selected) {
        return;
    }
    emp_table_select(table, row);
    if (table->on_select != NULL) {
        /* The app can delete the table here, thus this is the last step. */
        table->on_select(table->widget, row, table->component.user_data);
    }
}
