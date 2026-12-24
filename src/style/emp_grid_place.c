/* The cells for the children of a grid, in the row order of CSS (grid-auto-flow: row). The text is for LVGL 9. The
 * function start_frame describes LVGL 10.
 *
 * LVGL reads the cell from the style of each child, and it puts a child without a cell into the first one. After each
 * layout of a grid, LVGL sends an event to the container. This file then finds the cells and writes each cell that is
 * different as a local LVGL style of the child. LVGL then repeats the layout before it draws. The second layout finds
 * the same cells, thus it writes nothing and the layout ends. */

#include "style_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>

enum { ROWS_MAX = 128 }; /* with the rows that the placement adds */

/* --- The properties of this file ---
 * A cell in a property is a number: 256 * row + column. The first row and the first column are 1. 0: no value. */

static lv_style_prop_t columns_property; /* container: the columns of the style */
static lv_style_prop_t rows_property;    /* container: the rows of the style, without the added rows */
static lv_style_prop_t start_property;   /* child: col_start and row_start of the style */
static lv_style_prop_t placed_property;  /* child, local: the cell that this file wrote */

emp_result_t emp_layout_start(void)
{
    columns_property = lv_style_register_prop(LV_STYLE_PROP_FLAG_LAYOUT_UPDATE);
    rows_property = lv_style_register_prop(LV_STYLE_PROP_FLAG_LAYOUT_UPDATE);
    start_property = lv_style_register_prop(LV_STYLE_PROP_FLAG_LAYOUT_UPDATE);
    placed_property = lv_style_register_prop(LV_STYLE_PROP_FLAG_NONE);
    const bool complete = columns_property != LV_STYLE_PROP_INV && rows_property != LV_STYLE_PROP_INV &&
                          start_property != LV_STYLE_PROP_INV && placed_property != LV_STYLE_PROP_INV;
    return complete ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}

void emp_grid_write_tracks(lv_style_t *style, const int32_t *columns, const int32_t *rows)
{
    lv_style_set_prop(style, columns_property, (lv_style_value_t){.ptr = columns});
    lv_style_set_prop(style, rows_property, (lv_style_value_t){.ptr = rows});
}

void emp_grid_write_start(lv_style_t *style, int32_t column, int32_t row)
{
    if (column > 0 || row > 0) {
        lv_style_set_prop(style, start_property, (lv_style_value_t){.num = 256 * row + column});
    }
}

/* --- The children --- */

/* The first column and the first row are 0. */
typedef struct cell {
    int32_t column;
    int32_t row;
} cell_t;

typedef struct item {
    lv_obj_t *widget;
    bool is_app_cell; /* The app called lv_obj_set_grid_cell. */
    bool has_column;
    bool has_row;
    cell_t start; /* 0 for a value that the style does not have */
    int32_t width; /* columns */
    int32_t height; /* rows */
} item_t;

static int32_t number_of(cell_t cell)
{
    return 256 * (cell.row + 1) + cell.column + 1;
}

static cell_t get_cell(const lv_obj_t *child)
{
    return (cell_t){lv_obj_get_style_grid_cell_column_pos(child, LV_PART_MAIN),
                    lv_obj_get_style_grid_cell_row_pos(child, LV_PART_MAIN)};
}

static bool has_local(lv_obj_t *child, lv_style_prop_t property)
{
    lv_style_value_t value;
    return lv_obj_get_local_style_prop(child, property, &value, LV_PART_MAIN) == LV_STYLE_RES_FOUND;
}

/* This file never writes a local span, but lv_obj_set_grid_cell always does. */
static bool is_app_cell(lv_obj_t *child)
{
    if (!has_local(child, LV_STYLE_GRID_CELL_COLUMN_POS) && !has_local(child, LV_STYLE_GRID_CELL_ROW_POS)) {
        return false;
    }
    const int32_t placed = lv_obj_get_style_prop(child, LV_PART_MAIN, placed_property).num;
    return placed != number_of(get_cell(child)) || has_local(child, LV_STYLE_GRID_CELL_COLUMN_SPAN);
}

static item_t get_item(lv_obj_t *child, int32_t column_count)
{
    item_t item = {.widget = child, .is_app_cell = is_app_cell(child)};
    if (item.is_app_cell) {
        item.has_column = item.has_row = true;
        item.start = get_cell(child);
    } else {
        const int32_t start = lv_obj_get_style_prop(child, LV_PART_MAIN, start_property).num;
        item.has_column = start % 256 > 0;
        item.has_row = start / 256 > 0;
        item.start.column = item.has_column ? start % 256 - 1 : 0;
        item.start.row = item.has_row ? start / 256 - 1 : 0;
    }
    /* LVGL also shortens a child that needs more columns than the grid has. */
    item.start.column = LV_CLAMP(0, item.start.column, column_count - 1);
    item.width = lv_obj_get_style_grid_cell_column_span(child, LV_PART_MAIN);
    item.width = LV_CLAMP(1, item.width, column_count - item.start.column);
    item.height = lv_obj_get_style_grid_cell_row_span(child, LV_PART_MAIN);
    item.height = LV_CLAMP(1, item.height, ROWS_MAX);
    item.start.row = LV_CLAMP(0, item.start.row, ROWS_MAX - item.height);
    return item;
}

/* --- The cells in use --- */

typedef struct placement {
    int32_t column_count;
    int32_t row_count;            /* the rows that have a child */
    uint32_t used[ROWS_MAX];      /* one bit for each column */
    int32_t row_ends[ROWS_MAX];   /* the column after the last child that has only a row */
    cell_t cursor;                /* the cell of the last child that has no row */
    bool is_full;                 /* a child found no free cell */
} placement_t;

static uint32_t bits_of(const item_t *item, int32_t column)
{
    return ((1U << (uint32_t)item->width) - 1U) << (uint32_t)column;
}

static bool is_free(const placement_t *placement, const item_t *item, cell_t cell)
{
    if (cell.column + item->width > placement->column_count) {
        return false;
    }
    uint32_t used = 0;
    for (int32_t row = cell.row; row < cell.row + item->height; row++) {
        used |= placement->used[row];
    }
    return (used & bits_of(item, cell.column)) == 0U;
}

/* The style gives only the row. CSS adds a column if the row is full. LVGL cannot do this, thus the child then covers
 * the last columns. */
static cell_t find_column(placement_t *placement, const item_t *item)
{
    cell_t cell = {placement->row_ends[item->start.row], item->start.row};
    while (cell.column < placement->column_count && !is_free(placement, item, cell)) {
        cell.column++;
    }
    if (cell.column >= placement->column_count) {
        placement->is_full = true;
        cell.column = placement->column_count - item->width;
    }
    placement->row_ends[cell.row] = cell.column + item->width;
    return cell;
}

/* The style gives only the column, or nothing. The search never goes back to an earlier cell. */
static cell_t find_next(placement_t *placement, const item_t *item)
{
    cell_t cell = placement->cursor;
    if (item->has_column) {
        cell.row += item->start.column < cell.column ? 1 : 0;
        cell.column = item->start.column;
    }
    const int32_t last_row = ROWS_MAX - item->height;
    while (cell.row <= last_row && !is_free(placement, item, cell)) {
        if (!item->has_column && cell.column + item->width < placement->column_count) {
            cell.column++;
        } else {
            cell.column = item->start.column; /* 0 for a child without a column */
            cell.row++;
        }
    }
    if (cell.row > last_row) {
        placement->is_full = true;
        cell.row = last_row;
    }
    placement->cursor = cell;
    return cell;
}

/* The order of CSS: first the children with a full cell, then those with only a row, then the others. */
typedef enum step { STEP_CELL, STEP_ROW, STEP_OTHERS, STEP_COUNT } step_t;

static step_t step_of(const item_t *item)
{
    if (!item->has_row) {
        return STEP_OTHERS;
    }
    return item->has_column ? STEP_CELL : STEP_ROW;
}

static void write_cell(const item_t *item, cell_t cell)
{
    const cell_t old_cell = get_cell(item->widget);
    if (item->is_app_cell || (old_cell.column == cell.column && old_cell.row == cell.row)) {
        return;
    }
    lv_obj_set_local_style_prop(item->widget, placed_property, (lv_style_value_t){.num = number_of(cell)},
                                LV_PART_MAIN);
    lv_obj_set_style_grid_cell_column_pos(item->widget, cell.column, LV_PART_MAIN);
    lv_obj_set_style_grid_cell_row_pos(item->widget, cell.row, LV_PART_MAIN);
}

static void place_item(placement_t *placement, const item_t *item)
{
    cell_t cell = item->start;
    if (!item->has_row) {
        cell = find_next(placement, item);
    } else if (!item->has_column) {
        cell = find_column(placement, item);
    }
    const int32_t end = cell.row + item->height;
    for (int32_t row = cell.row; row < end; row++) {
        placement->used[row] |= bits_of(item, cell.column);
    }
    placement->row_count = LV_MAX(placement->row_count, end);
    write_cell(item, cell);
}

/* --- The container --- */

/* LVGL reads the tracks from these lists. They are local LVGL styles, as the cells. The sheet must not write the
 * properties of LVGL for the tracks, because a state block of the sheet is stronger than a local style, and it does not
 * have the added rows. */
typedef struct grid {
    lv_obj_t *container;
    bool is_active; /* The container has lists and its children can have cells from this file. */
    bool is_full;   /* The log has the message. */
    int32_t columns[EMP_TRACKS_MAX + 1];
    int32_t rows[ROWS_MAX + 1]; /* with the added rows */
} grid_t;

/* Returns the tracks of the style, or NULL if the container is not a grid of Empennage. */
static const int32_t *get_tracks(const lv_obj_t *container, lv_style_prop_t property)
{
    return lv_obj_get_style_layout(container, LV_PART_MAIN) == LV_LAYOUT_GRID
               ? lv_obj_get_style_prop(container, LV_PART_MAIN, property).ptr
               : NULL;
}

static bool is_grid(const lv_obj_t *container)
{
    return get_tracks(container, rows_property) != NULL;
}

static int32_t count_columns(const lv_obj_t *container)
{
    const int32_t *tracks = lv_obj_get_style_grid_column_dsc_array(container, LV_PART_MAIN);
    int32_t count = 0;
    while (tracks != NULL && count < EMP_TRACKS_MAX && tracks[count] != LV_GRID_TEMPLATE_LAST) {
        count++;
    }
    return LV_MAX(count, 1);
}

typedef struct track_list {
    lv_style_prop_t property; /* the property of LVGL */
    int32_t *tracks;          /* a member of grid_t */
    int32_t capacity;
} track_list_t;

static track_list_t columns_of(grid_t *grid)
{
    return (track_list_t){LV_STYLE_GRID_COLUMN_DSC_ARRAY, grid->columns, EMP_TRACKS_MAX};
}

static track_list_t rows_of(grid_t *grid)
{
    return (track_list_t){LV_STYLE_GRID_ROW_DSC_ARRAY, grid->rows, ROWS_MAX};
}

/* Copies the tracks of the style and adds tracks up to the count. An added track is as large as its children. */
static void write_list(lv_obj_t *container, track_list_t list, const int32_t *style_tracks, int32_t needed_count)
{
    lv_style_value_t active;
    const bool has_list = lv_obj_get_local_style_prop(container, list.property, &active, LV_PART_MAIN) ==
                          LV_STYLE_RES_FOUND;
    if (has_list && active.ptr != list.tracks) {
        return; /* The app called lv_obj_set_grid_dsc_array. */
    }
    bool is_changed = !has_list;
    bool is_style_track = true;
    int32_t count = 0;
    while (count < list.capacity) {
        is_style_track = is_style_track && style_tracks[count] != LV_GRID_TEMPLATE_LAST;
        if (!is_style_track && count >= needed_count) {
            break;
        }
        const int32_t track = is_style_track ? style_tracks[count] : LV_GRID_CONTENT;
        is_changed = is_changed || list.tracks[count] != track;
        list.tracks[count] = track;
        count++;
    }
    if (is_changed || list.tracks[count] != LV_GRID_TEMPLATE_LAST) {
        list.tracks[count] = LV_GRID_TEMPLATE_LAST;
        lv_obj_set_local_style_prop(container, list.property, (lv_style_value_t){.ptr = list.tracks}, LV_PART_MAIN);
    }
}

static void remove_list(lv_obj_t *container, track_list_t list)
{
    lv_style_value_t active;
    if (lv_obj_get_local_style_prop(container, list.property, &active, LV_PART_MAIN) == LV_STYLE_RES_FOUND &&
        active.ptr == list.tracks) {
        (void)lv_obj_remove_local_style_prop(container, list.property, LV_PART_MAIN);
    }
}

/* LVGL calculates no layout and sends no event for a grid without tracks. Thus the lists must exist before the first
 * layout. place_children adds the rows later. The change of a list sends the event for a style change again, but the
 * second call writes nothing. */
static void prepare_lists(lv_obj_t *container, grid_t *grid)
{
    grid->is_active = true;
    write_list(container, columns_of(grid), get_tracks(container, columns_property), 0);
    if (!has_local(container, LV_STYLE_GRID_ROW_DSC_ARRAY)) {
        write_list(container, rows_of(grid), get_tracks(container, rows_property), 0);
    }
}

static void place_children(lv_obj_t *container, grid_t *grid)
{
    prepare_lists(container, grid);
    placement_t placement = {.column_count = count_columns(container)};
    const int32_t child_count = (int32_t)lv_obj_get_child_count(container);
    for (int step = STEP_CELL; step < STEP_COUNT; step++) {
        for (int32_t i = 0; i < child_count; i++) {
            lv_obj_t *child = lv_obj_get_child(container, i);
            if (lv_obj_is_layout_positioned(child)) {
                const item_t item = get_item(child, placement.column_count);
                if (step_of(&item) == (step_t)step) {
                    place_item(&placement, &item);
                }
            }
        }
    }
    write_list(container, rows_of(grid), get_tracks(container, rows_property), placement.row_count);
    if (placement.is_full && !grid->is_full) {
        emp_log(EMP_LOG_WARNING, "A grid has no free cell for a child, thus two children use the same cell.");
    }
    grid->is_full = placement.is_full;
}

/* Removes what this file wrote, because the container is not a grid now. */
static void clear_grid(lv_obj_t *container, grid_t *grid)
{
    grid->is_active = false; /* The changes below send the event again. */
    const int32_t child_count = (int32_t)lv_obj_get_child_count(container);
    for (int32_t i = 0; i < child_count; i++) {
        lv_obj_t *child = lv_obj_get_child(container, i);
        if (has_local(child, placed_property)) {
            if (!is_app_cell(child)) {
                (void)lv_obj_remove_local_style_prop(child, LV_STYLE_GRID_CELL_COLUMN_POS, LV_PART_MAIN);
                (void)lv_obj_remove_local_style_prop(child, LV_STYLE_GRID_CELL_ROW_POS, LV_PART_MAIN);
            }
            (void)lv_obj_remove_local_style_prop(child, placed_property, LV_PART_MAIN);
        }
    }
    remove_list(container, columns_of(grid));
    remove_list(container, rows_of(grid));
}

#if LVGL_VERSION_MAJOR >= 10
/* LVGL 10 has no event after a layout, and it does not repeat a layout. Thus the placement runs at the start of each
 * frame, before the layout. */
static void start_frame(lv_event_t *event)
{
    grid_t *grid = lv_event_get_user_data(event);
    if (is_grid(grid->container)) {
        place_children(grid->container, grid);
    }
}

static bool watch_layout(grid_t *grid)
{
    return lv_display_add_event_cb(lv_obj_get_display(grid->container), start_frame, LV_EVENT_REFR_START, grid) != NULL;
}

static void stop_watch(grid_t *grid)
{
    /* The app can move a widget to a different display. */
    for (lv_display_t *display = lv_display_get_next(NULL); display != NULL; display = lv_display_get_next(display)) {
        (void)lv_display_remove_event_cb_with_user_data(display, start_frame, grid);
    }
}

static bool is_after_layout(lv_event_code_t code)
{
    (void)code;
    return false;
}
#else
static bool watch_layout(grid_t *grid)
{
    (void)grid; /* watch_container receives the event. */
    return true;
}

static void stop_watch(grid_t *grid)
{
    (void)grid;
}

static bool is_after_layout(lv_event_code_t code)
{
    return code == LV_EVENT_LAYOUT_CHANGED;
}
#endif

static void release_grid(lv_obj_t *container, void *data)
{
    grid_t *grid = data;
    (void)container;
    stop_watch(grid);
    emp_free(grid);
}

static void watch_container(lv_event_t *event)
{
    lv_obj_t *container = lv_event_get_current_target_obj(event);
    grid_t *grid = lv_event_get_user_data(event);
    if (lv_event_get_target_obj(event) != container) {
        return; /* The event is from a child. */
    }
    const lv_event_code_t code = lv_event_get_code(event);
    if (is_after_layout(code) && is_grid(container)) {
        place_children(container, grid);
    } else if (code == LV_EVENT_STYLE_CHANGED || code == LV_EVENT_STATE_CHANGED) {
        /* Before the first frame, LVGL sends only the second event for a new state. */
        if (is_grid(container)) {
            prepare_lists(container, grid);
        } else if (grid->is_active) {
            clear_grid(container, grid);
        }
    } else if (code == LV_EVENT_DELETE) {
        (void)lv_obj_remove_event_cb_with_user_data(container, watch_container, grid);
        release_grid(container, grid);
    }
}

static bool has_grid(const emp_sheet_t *sheet)
{
    bool found = false;
    for (size_t i = 0; i < sheet->block_count && !found; i++) {
        lv_style_value_t value;
        found = lv_style_get_prop(&sheet->blocks[i].style, rows_property, &value) == LV_STYLE_RES_FOUND;
    }
    return found;
}

bool emp_layout_is_watch(lv_event_cb_t function)
{
    return function == watch_container;
}

emp_result_t emp_layout_watch(lv_obj_t *widget, const emp_sheet_t *sheet)
{
    if (!has_grid(sheet) || emp_style_callback_exists(widget, watch_container)) {
        return EMP_OK;
    }
    grid_t *grid = emp_alloc_zeroed(1, sizeof(*grid));
    if (grid == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    grid->container = widget;
    const emp_style_callback_t callback = {watch_container, LV_EVENT_ALL, grid, release_grid};
    if (!watch_layout(grid) || emp_style_callback_add(widget, &callback) != EMP_OK) {
        release_grid(widget, grid);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    return EMP_OK;
}
