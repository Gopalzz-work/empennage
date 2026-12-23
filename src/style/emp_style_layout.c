/* Flex, grid, place and size. emp_grid_place.c finds the cells for the children of a grid. */

#include "style_private.h"

#include <math.h>

static void set_number(lv_style_t *style, lv_style_prop_t property, int32_t number)
{
    lv_style_set_prop(style, property, (lv_style_value_t){.num = number});
}

/* --- Flex and grid --- */

static bool is_flex(emp_flow_t flow)
{
    return flow >= EMP_ROW && flow <= EMP_COLUMN_REVERSE;
}

static void write_flow(emp_flow_t flow, lv_style_t *style)
{
    static const lv_flex_flow_t flex_flows[] = {
        [EMP_ROW] = LV_FLEX_FLOW_ROW,
        [EMP_ROW_WRAP] = LV_FLEX_FLOW_ROW_WRAP,
        [EMP_ROW_REVERSE] = LV_FLEX_FLOW_ROW_REVERSE,
        [EMP_COLUMN] = LV_FLEX_FLOW_COLUMN,
        [EMP_COLUMN_WRAP] = LV_FLEX_FLOW_COLUMN_WRAP,
        [EMP_COLUMN_REVERSE] = LV_FLEX_FLOW_COLUMN_REVERSE,
    };
    if (is_flex(flow)) {
        set_number(style, LV_STYLE_LAYOUT, LV_LAYOUT_FLEX);
        set_number(style, LV_STYLE_FLEX_FLOW, (int32_t)flex_flows[flow]);
    } else if (flow == EMP_GRID) {
        set_number(style, LV_STYLE_LAYOUT, LV_LAYOUT_GRID);
    } else if (flow == EMP_FLOW_NONE) {
        set_number(style, LV_STYLE_LAYOUT, LV_LAYOUT_NONE);
    }
}

static void write_flex_align(lv_style_t *style, lv_style_prop_t property, emp_align_t align)
{
    static const lv_flex_align_t flex_aligns[] = {
        [EMP_START] = LV_FLEX_ALIGN_START,          [EMP_CENTER] = LV_FLEX_ALIGN_CENTER,
        [EMP_END] = LV_FLEX_ALIGN_END,              [EMP_STRETCH] = LV_FLEX_ALIGN_START,
        [EMP_BETWEEN] = LV_FLEX_ALIGN_SPACE_BETWEEN, [EMP_AROUND] = LV_FLEX_ALIGN_SPACE_AROUND,
        [EMP_EVENLY] = LV_FLEX_ALIGN_SPACE_EVENLY,
    };
    if (align != EMP_ALIGN_UNSET) {
        set_number(style, property, (int32_t)flex_aligns[align]);
    }
}

static void write_grid_align(lv_style_t *style, lv_style_prop_t property, emp_align_t align)
{
    static const lv_grid_align_t grid_aligns[] = {
        [EMP_START] = LV_GRID_ALIGN_START,          [EMP_CENTER] = LV_GRID_ALIGN_CENTER,
        [EMP_END] = LV_GRID_ALIGN_END,              [EMP_STRETCH] = LV_GRID_ALIGN_STRETCH,
        [EMP_BETWEEN] = LV_GRID_ALIGN_SPACE_BETWEEN, [EMP_AROUND] = LV_GRID_ALIGN_SPACE_AROUND,
        [EMP_EVENLY] = LV_GRID_ALIGN_SPACE_EVENLY,
    };
    if (align != EMP_ALIGN_UNSET) {
        set_number(style, property, (int32_t)grid_aligns[align]);
    }
}

/* LVGL puts the last child of a reverse row at the left end, but the row must begin at the right end. */
static emp_align_t find_main_align(const emp_style_values_t *values)
{
    if (values->flow != EMP_ROW_REVERSE && values->flow != EMP_COLUMN_REVERSE) {
        return values->justify;
    }
    switch (values->justify) {
    case EMP_ALIGN_UNSET:
    case EMP_START:
        return EMP_END;
    case EMP_END:
        return EMP_START;
    default:
        return values->justify;
    }
}

/* LVGL makes a line only as high as its highest child. In CSS, the line of a row without wrap has the height of the
 * row. The place of the line in the row corrects this. */
static emp_align_t find_line_align(const emp_style_values_t *values)
{
    const bool wraps = values->flow == EMP_ROW_WRAP || values->flow == EMP_COLUMN_WRAP;
    if (values->content != EMP_ALIGN_UNSET && (wraps || values->flow == EMP_FLOW_UNSET)) {
        return values->content;
    }
    /* CSS gives each line an equal part of the free space. With the children in the center, this has the same result. */
    return wraps && values->items == EMP_CENTER ? EMP_AROUND : values->items;
}

static void write_align(const emp_style_values_t *values, lv_style_t *style)
{
    if (values->flow != EMP_GRID) {
        write_flex_align(style, LV_STYLE_FLEX_MAIN_PLACE, find_main_align(values));
        write_flex_align(style, LV_STYLE_FLEX_CROSS_PLACE, values->items);
        write_flex_align(style, LV_STYLE_FLEX_TRACK_PLACE, find_line_align(values));
    }
    if (values->flow == EMP_GRID || values->flow == EMP_FLOW_UNSET) {
        write_grid_align(style, LV_STYLE_GRID_COLUMN_ALIGN, values->justify);
        write_grid_align(style, LV_STYLE_GRID_ROW_ALIGN, values->content);
    }
}

/* share is the LVGL value for EMP_FR(1). A container with the size of its content has no free space to share. */
static int32_t find_track_size(const emp_sheet_key_t *key, float track, int32_t share)
{
    if (track == EMP_FIT) {
        return LV_GRID_CONTENT;
    }
    if (track > EMP_FR(0)) {
        const int32_t shares = (int32_t)lroundf(track - EMP_FR(0));
        return share == LV_GRID_CONTENT ? share : LV_GRID_FR(LV_CLAMP(1, shares, 99));
    }
    return emp_steps(key, track);
}

/* Writes the list for LVGL. It has a minimum of one track, because LVGL cannot place a child without a track. */
static void write_tracks(const emp_sheet_key_t *key, const float tracks[EMP_TRACKS_MAX], float count, int32_t share,
                         int32_t only_track, int32_t list[EMP_TRACKS_MAX + 1])
{
    size_t end = 0;
    if (tracks[0] != 0.0f) {
        for (; end < EMP_TRACKS_MAX && tracks[end] != 0.0f; end++) {
            list[end] = find_track_size(key, tracks[end], share);
        }
    } else {
        for (; end < EMP_TRACKS_MAX && (float)end < count; end++) {
            list[end] = share;
        }
    }
    if (end == 0U) {
        list[0] = only_track;
        end = 1;
    }
    list[end] = LV_GRID_TEMPLATE_LAST;
}

static void write_grid(const emp_sheet_key_t *key, const emp_style_values_t *values, emp_sheet_block_t *block)
{
    const int32_t column_share = values->w == EMP_FIT ? LV_GRID_CONTENT : LV_GRID_FR(1);
    const int32_t row_share = values->h == EMP_FIT ? LV_GRID_CONTENT : LV_GRID_FR(1);
    write_tracks(key, values->col_tracks, values->cols, column_share, column_share, block->columns);
    write_tracks(key, values->row_tracks, values->rows, row_share, LV_GRID_CONTENT, block->rows);
    lv_style_set_grid_column_dsc_array(&block->style, block->columns);
    lv_style_set_grid_row_dsc_array(&block->style, block->rows);
    emp_grid_write_rows(&block->style, block->rows);
}

static void write_gap(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    const float columns = values->gap_x != 0.0f ? values->gap_x : values->gap;
    const float rows = values->gap_y != 0.0f ? values->gap_y : values->gap;
    if (columns != 0.0f) {
        set_number(style, LV_STYLE_PAD_COLUMN, emp_steps(key, columns));
    }
    if (rows != 0.0f) {
        set_number(style, LV_STYLE_PAD_ROW, emp_steps(key, rows));
    }
}

/* --- Place in the layout of the parent --- */

static void write_whole(lv_style_t *style, lv_style_prop_t property, float value, int32_t minimum, int32_t maximum)
{
    if (value != 0.0f) {
        const int32_t whole = (int32_t)lroundf(emp_number(value));
        set_number(style, property, LV_CLAMP(minimum, whole, maximum));
    }
}

static void write_place(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    write_whole(style, LV_STYLE_FLEX_GROW, values->grow, values->grow == EMP_ZERO ? 0 : 1, UINT8_MAX);
    write_whole(style, LV_STYLE_GRID_CELL_COLUMN_SPAN, values->col_span, 1, EMP_TRACKS_MAX);
    write_whole(style, LV_STYLE_GRID_CELL_ROW_SPAN, values->row_span, 1, EMP_TRACKS_MAX);
    write_grid_align(style, LV_STYLE_GRID_CELL_X_ALIGN, values->justify_self);
    write_grid_align(style, LV_STYLE_GRID_CELL_Y_ALIGN, values->self);
    emp_grid_write_start(style, (int32_t)emp_number(values->col_start), (int32_t)emp_number(values->row_start));

    const struct {
        float steps;
        lv_style_prop_t property;
    } offsets[] = {
        {values->left, LV_STYLE_X},
        {values->top, LV_STYLE_Y},
        {values->translate_x, LV_STYLE_TRANSLATE_X},
        {values->translate_y, LV_STYLE_TRANSLATE_Y},
    };
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
        if (offsets[i].steps != 0.0f) {
            set_number(style, offsets[i].property, emp_steps(key, offsets[i].steps));
        }
    }
}

/* --- Size --- */

/* LVGL has only whole percents. The result is rounded down, thus the parts of a row are never wider than the row. */
static int32_t find_percent(float fraction)
{
    const float percent = (fraction - EMP_FRACTION(0, 1)) / 10000.0f;
    return LV_PCT((int32_t)floorf(percent + 0.01f)); /* 0.01: the number is not exact in binary. */
}

static void write_size(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style)
{
    const struct {
        float size;
        lv_style_prop_t property;
    } sizes[] = {
        {values->w, LV_STYLE_WIDTH},          {values->h, LV_STYLE_HEIGHT},
        {values->min_w, LV_STYLE_MIN_WIDTH},  {values->min_h, LV_STYLE_MIN_HEIGHT},
        {values->max_w, LV_STYLE_MAX_WIDTH},  {values->max_h, LV_STYLE_MAX_HEIGHT},
    };
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        const float size = sizes[i].size;
        if (size == EMP_FIT) {
            set_number(style, sizes[i].property, LV_SIZE_CONTENT);
        } else if (size > EMP_FRACTION(0, 1)) {
            set_number(style, sizes[i].property, find_percent(size));
        } else if (size != 0.0f) {
            set_number(style, sizes[i].property, emp_steps(key, size));
        }
    }
}

void emp_write_layout(const emp_sheet_key_t *key, const emp_style_values_t *values, emp_sheet_block_t *block)
{
    write_flow(values->flow, &block->style);
    write_align(values, &block->style);
    write_gap(key, values, &block->style);
    if (values->flow == EMP_GRID) {
        write_grid(key, values, block);
    }
    write_place(key, values, &block->style);
    write_size(key, values, &block->style);
}
