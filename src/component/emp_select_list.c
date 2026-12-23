/* The open list of a select: an overlay with a panel. The panel gets the keys. It has a body that scrolls.
 *
 * Only the visible items have row widgets. When the user scrolls, a widget that leaves the visible area gets an item that
 * enters it. */

#include "overlay_private.h"
#include "row_height_private.h"
#include "select_private.h"

#include <emp_internal/log.h>
#include <empennage/display.h>
#include <empennage/key.h>

#include <math.h>
#include <string.h>

/* Logical pixels */
#define GAP 4.0f       /* between the select and the list. The focus ring of the select is there. */
#define MARGIN 4.0f    /* between the list and the top or the bottom of the window */
#define WIDTH_MIN 96.0f /* The list of a narrow select is wider than the select. */

/* If there is not sufficient space for this number of rows above or below the select, the list covers the select. */
enum { ROWS_MIN = 3 };

/* --- Styles --- */

static const emp_style_t overlay_style = {.name = "select overlay", .w = EMP_FULL, .h = EMP_FULL};

/* The top layer of LVGL has no text style. update_font copies the font fields of the select. */
static const emp_style_t panel_style = {
    .name = "select list",
    .pad = 1, .pad_r = EMP_ZERO, .bg = EMP_POPOVER, .radius = EMP_RADIUS_MD, .border = 1, .border_color = EMP_BORDER,
    .shadow = EMP_SHADOW_MD, .text_color = EMP_POPOVER_FOREGROUND,
};

/* The scrollbar is in the space at the right, thus it does not cover a row. */
static const emp_style_t body_style = {.name = "select list body", .w = EMP_FULL, .h = EMP_FULL, .pad_r = 1};

static const emp_style_t scrollbar_style = {
    .name = "select list scrollbar",
    .w = 1, .radius = EMP_RADIUS_FULL, .bg = EMP_MUTED_FOREGROUND, .bg.opacity = 50,
};

/* A widget changes its item while the user scrolls, thus a transition would show the color of a different item. */
static const emp_style_t row_style = {
    .name = "select item",
    .flow = EMP_ROW, .items = EMP_CENTER, .gap = 2, .w = EMP_FULL, .h = EMP_FIT, .min_h = EMP_TARGET_MIN, .pad_x = 2,
    .radius = EMP_RADIUS_SM, .transition = EMP_TRANSITION_NONE,
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5},
    .focus = {.outline = 2, .outline_offset = -2, .outline_color = EMP_RING},
    .pressed = {.bg = EMP_ACCENT, .bg.mix = 15},
};

/* The height follows the font. With the font of the size, the rows have 29, 33 and 40 logical pixels. */
static const emp_style_t row_sizes[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "select item sm", .pad_y = 1.5f},
    [EMP_SIZE_MD] = {.name = "select item md", .pad_y = 2},
    [EMP_SIZE_LG] = {.name = "select item lg", .pad_y = 2.5f},
};

/* The mark has the same width in each row, thus all texts start at the same place. */
static const emp_style_t mark_style = {.name = "select mark", .w = 4, .text_color = EMP_PRIMARY};

static const emp_style_t text_style = {.name = "select item text", .grow = 1};

/* The panel has the focus while the list is open. The select then shows the same ring as with the focus. */
static const emp_style_t open_style = {
    .name = "select open",
    .outline = 2, .outline_offset = 2, .outline_color = EMP_RING,
};

/* U+2713, a check mark. Inter has it. */
static const char mark_text[] = "\xE2\x9C\x93";

/* --- Parts --- */

/* The app can delete each widget of the top layer. The list then continues without it. */
static lv_obj_t *panel_of(const emp_select_t *select)
{
    return lv_obj_get_child(select->overlay, 0);
}

static lv_obj_t *body_of(const emp_select_t *select)
{
    const lv_obj_t *panel = panel_of(select);
    return panel != NULL ? lv_obj_get_child(panel, 0) : NULL;
}

/* Returns the item that the row shows, or EMP_NO_INDEX. */
static uint32_t item_of(const emp_select_t *select, const lv_obj_t *row)
{
    const int32_t slot = lv_obj_get_index(row);
    return slot >= 0 && slot < EMP_SELECT_SLOT_COUNT ? select->slot_items[slot] : EMP_NO_INDEX;
}

/* --- Rows --- */

static void show_mark(const lv_obj_t *row, bool is_selected)
{
    lv_obj_t *mark = lv_obj_get_child(row, 0);
    const char *text = is_selected ? mark_text : "";
    if (mark != NULL && strcmp(lv_label_get_text(mark), text) != 0) {
        lv_label_set_text_static(mark, text);
    }
}

static void show_row(emp_select_t *select, lv_obj_t *row, uint32_t slot, uint32_t item)
{
    if (select->slot_items[slot] != item) {
        select->slot_items[slot] = item;
        lv_obj_set_hidden(row, item == EMP_NO_INDEX);
        /* The mouse was above the old item. */
        lv_obj_remove_state(row, (lv_state_t)(LV_STATE_HOVERED | LV_STATE_PRESSED));
        lv_obj_t *label = lv_obj_get_child(row, 1);
        if (label != NULL && item != EMP_NO_INDEX) {
            lv_label_set_text(label, select->items[item]);
        }
    }
    if (item != EMP_NO_INDEX) {
        lv_obj_set_y(row, (int32_t)item * select->row_height);
        lv_obj_set_state(row, (lv_state_t)(LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY), item == select->active);
        show_mark(row, item == select->selected);
    }
}

/* Gives each visible item a row. An item keeps its row while it is visible. */
static void show_rows(emp_select_t *select)
{
    lv_obj_t *body = body_of(select);
    if (body == NULL || select->row_height == 0) {
        return;
    }
    const uint32_t row_count = LV_MIN(lv_obj_get_child_count(body), (uint32_t)EMP_SELECT_SLOT_COUNT);
    const uint32_t visible = (uint32_t)(LV_MAX(lv_obj_get_content_height(body), 0) / select->row_height) + 2U;
    const uint32_t used = LV_MIN(LV_MIN(visible, select->item_count), row_count);
    const uint32_t scrolled = (uint32_t)(LV_MAX(lv_obj_get_scroll_y(body), 0) / select->row_height);
    const uint32_t first = LV_MIN(scrolled, select->item_count - used);
    for (uint32_t i = 0; i < used; i++) {
        const uint32_t slot = (first + i) % used;
        show_row(select, lv_obj_get_child(body, (int32_t)slot), slot, first + i);
    }
    for (uint32_t i = used; i < row_count; i++) {
        show_row(select, lv_obj_get_child(body, (int32_t)i), i, EMP_NO_INDEX);
    }
}

/* Scrolls only as far as necessary. */
static void show_active(emp_select_t *select)
{
    lv_obj_t *body = body_of(select);
    if (body == NULL) {
        return;
    }
    const int32_t height = lv_obj_get_content_height(body);
    const int32_t end = LV_MAX((int32_t)select->item_count * select->row_height - height, 0);
    const int32_t top = (int32_t)select->active * select->row_height;
    const int32_t old_scroll = lv_obj_get_scroll_y(body);
    int32_t scroll = LV_MAX(old_scroll, top + select->row_height - height);
    scroll = LV_CLAMP(0, LV_MIN(scroll, top), end);
    if (scroll != old_scroll) {
        lv_obj_scroll_to_y(body, scroll, LV_ANIM_OFF);
    }
    show_rows(select);
}

/* --- Place --- */

/* All values are display pixels. */
static lv_area_t find_place(const emp_select_t *select, int32_t frame)
{
    lv_display_t *display = lv_obj_get_display(select->widget);
    const float scale = emp_display_scale(display);
    const int32_t gap = (int32_t)lroundf(GAP * scale);
    const int32_t margin = (int32_t)lroundf(MARGIN * scale);
    const int32_t window_width = lv_display_get_horizontal_resolution(display);
    const int32_t window_height = lv_display_get_vertical_resolution(display);
    lv_area_t closed;
    lv_obj_get_coords(select->widget, &closed);

    const int32_t rows = (int32_t)LV_MIN(select->item_count, (uint32_t)EMP_SELECT_ROWS_MAX);
    const int32_t wanted = rows * select->row_height + frame;
    const int32_t smallest = LV_MIN(rows, (int32_t)ROWS_MIN) * select->row_height + frame;
    const int32_t below = window_height - margin - (closed.y2 + 1 + gap);
    const int32_t above = closed.y1 - gap - margin;
    const bool is_below = wanted <= below || below >= above;
    const int32_t limit = LV_MAX(window_height - 2 * margin, 1);
    const int32_t height = LV_MIN(LV_MIN(wanted, LV_MAX(is_below ? below : above, smallest)), limit);
    const int32_t y = is_below ? closed.y2 + 1 + gap : closed.y1 - gap - height;
    const int32_t width = LV_MIN(LV_MAX(lv_area_get_width(&closed), (int32_t)lroundf(WIDTH_MIN * scale)), window_width);

    lv_area_t place;
    place.x1 = LV_CLAMP(0, closed.x1, window_width - width);
    place.y1 = LV_CLAMP(margin, y, LV_MAX(window_height - margin - height, margin));
    place.x2 = place.x1 + width - 1;
    place.y2 = place.y1 + height - 1;
    return place;
}

/* The user sees the same text in the select and in the list. The style of the app, the theme and the display scale can
 * change the font at any time. */
static void update_font(const emp_select_t *select, lv_obj_t *panel)
{
    const lv_obj_t *source = select->widget;
    const lv_font_t *font = lv_obj_get_style_text_font(source, LV_PART_MAIN);
    const int32_t letter_space = lv_obj_get_style_text_letter_space(source, LV_PART_MAIN);
    const int32_t line_space = lv_obj_get_style_text_line_space(source, LV_PART_MAIN);
    const lv_text_decor_t lines = lv_obj_get_style_text_decor(source, LV_PART_MAIN);
    if (font != lv_obj_get_style_text_font(panel, LV_PART_MAIN)) {
        lv_obj_set_style_text_font(panel, font, LV_PART_MAIN);
    }
    if (letter_space != lv_obj_get_style_text_letter_space(panel, LV_PART_MAIN)) {
        lv_obj_set_style_text_letter_space(panel, letter_space, LV_PART_MAIN);
    }
    if (line_space != lv_obj_get_style_text_line_space(panel, LV_PART_MAIN)) {
        lv_obj_set_style_text_line_space(panel, line_space, LV_PART_MAIN);
    }
    if (lines != lv_obj_get_style_text_decor(panel, LV_PART_MAIN)) {
        lv_obj_set_style_text_decor(panel, lines, LV_PART_MAIN);
    }
}

static bool is_same_place(const lv_area_t *first, const lv_area_t *second)
{
    return first->x1 == second->x1 && first->y1 == second->y1 && first->x2 == second->x2 && first->y2 == second->y2;
}

/* Puts the list beside the select. The function changes nothing if the select, its font, the window and the display scale
 * are the same as before. */
static void update_place(emp_select_t *select)
{
    lv_obj_t *panel = panel_of(select);
    const lv_obj_t *body = body_of(select);
    /* show_rows never hides the first row. */
    const lv_obj_t *row = body != NULL ? lv_obj_get_child(body, 0) : NULL;
    if (row == NULL) {
        return;
    }
    update_font(select, panel);
    lv_obj_update_layout(select->widget);
    lv_obj_update_layout(panel);
    const int32_t row_height = LV_MIN(lv_obj_get_height(row), emp_row_height_max(select->item_count));
    const bool has_new_rows = row_height != select->row_height;
    select->row_height = row_height;
    const int32_t frame = lv_obj_get_style_space_top(panel, LV_PART_MAIN) + lv_obj_get_style_space_bottom(panel, LV_PART_MAIN);
    const lv_area_t place = find_place(select, frame);
    const bool has_new_height = lv_area_get_height(&place) != lv_area_get_height(&select->place);
    if (has_new_rows || !is_same_place(&place, &select->place)) {
        select->place = place;
        lv_obj_set_pos(panel, place.x1, place.y1);
        lv_obj_set_size(panel, lv_area_get_width(&place), lv_area_get_height(&place));
        lv_obj_update_layout(panel);
    }
    if (has_new_rows || has_new_height) {
        show_active(select);
    }
}

/* A hidden widget and a widget of a screen that is not active are not in the window. */
static bool is_in_window(const lv_obj_t *widget)
{
    const lv_obj_t *root = widget;
    for (const lv_obj_t *part = widget; part != NULL; part = lv_obj_get_parent(part)) {
        if (lv_obj_is_hidden(part)) {
            return false;
        }
        root = part;
    }
    lv_display_t *display = lv_obj_get_display(widget);
    return root == lv_display_get_screen_active(display) || root == lv_display_get_layer_top(display) ||
           root == lv_display_get_layer_sys(display) || root == lv_display_get_layer_bottom(display);
}

/* Runs before each frame. The select can move at any time, for example if the app scrolls its container. */
static void follow_select(lv_event_t *event)
{
    emp_select_t *select = lv_event_get_user_data(event);
    if (is_in_window(select->widget)) {
        update_place(select);
    } else {
        emp_select_close(select); /* The last step */
    }
}

/* --- Events --- */

static void report_content(lv_event_t *event)
{
    const emp_select_t *select = lv_event_get_user_data(event);
    lv_point_t *size = lv_event_get_self_size_info(event);
    size->y = LV_MAX(size->y, (int32_t)select->item_count * select->row_height);
}

static void scroll(lv_event_t *event)
{
    show_rows(lv_event_get_user_data(event));
}

static void press_row(lv_event_t *event)
{
    emp_select_t *select = lv_event_get_user_data(event);
    select->pressed = item_of(select, lv_event_get_current_target_obj(event));
}

static void click_row(lv_event_t *event)
{
    const emp_select_t *select = lv_event_get_user_data(event);
    const uint32_t item = item_of(select, lv_event_get_current_target_obj(event));
    if (item != EMP_NO_INDEX && item == select->pressed) {
        emp_select_choose(select, item); /* The last step, because the app can delete the select. */
    }
}

/* Returns EMP_NO_INDEX for a key that does not move. */
static uint32_t item_for_key(emp_select_t *select, uint32_t key)
{
    const lv_obj_t *body = body_of(select);
    const int32_t height = body != NULL ? lv_obj_get_content_height(body) : 0;
    const uint32_t page = select->row_height > 0 ? (uint32_t)LV_MAX(height / select->row_height, 1) : 1U;
    const uint32_t last = select->item_count - 1U;
    const uint32_t active = select->active;
    switch (key) {
    case LV_KEY_HOME:
        return 0;
    case LV_KEY_END:
        return last;
    case LV_KEY_UP:
        return active - LV_MIN(1U, active);
    case LV_KEY_DOWN:
        return active + LV_MIN(1U, last - active);
    case EMP_KEY_PAGE_UP:
        return active - LV_MIN(page, active);
    case EMP_KEY_PAGE_DOWN:
        return active + LV_MIN(page, last - active);
    default:
        return emp_select_find(select, key);
    }
}

static void handle_key(lv_event_t *event)
{
    emp_select_t *select = lv_event_get_user_data(event);
    const uint32_t key = lv_event_get_key(event);
    if (key == ' ') {
        if (!emp_key_is_repeated()) {
            emp_select_choose(select, select->active); /* The last step */
        }
        return;
    }
    const uint32_t item = item_for_key(select, key);
    if (item != EMP_NO_INDEX) {
        select->active = item;
        show_active(select);
    }
}

/* LVGL sends a click for Enter. A click with the mouse between the rows has no effect. */
static void click_panel(lv_event_t *event)
{
    const emp_select_t *select = lv_event_get_user_data(event);
    const lv_indev_t *device = lv_event_get_indev(event);
    if (device != NULL && lv_indev_get_type(device) == LV_INDEV_TYPE_KEYPAD) {
        emp_select_choose(select, select->active); /* The last step */
    }
}

/* The overlay is the only other widget in the Tab order of the list, thus it gets the focus after Tab and Shift+Tab. LVGL
 * sends no LV_EVENT_KEY for these keys. */
static void close_after_tab(lv_event_t *event)
{
    emp_select_close(lv_event_get_user_data(event));
}

static void dismiss(lv_obj_t *overlay, void *data)
{
    (void)overlay;
    emp_select_close(data);
}

/* Runs before the overlay gives the focus back. A callback of the app for the focus can delete the select. */
static void forget_list(lv_event_t *event)
{
    emp_select_t *select = lv_event_get_user_data(event);
    (void)lv_display_remove_event_cb_with_user_data(lv_obj_get_display(select->overlay), follow_select, select);
    select->overlay = NULL;
    if (select->widget != NULL) {
        (void)emp_style_remove(select->widget, &open_style); /* It is always there. */
    }
}

/* --- Open --- */

static emp_result_t add_label(lv_obj_t *row, const emp_style_t *style)
{
    lv_obj_t *label = lv_label_create(row);
    if (label == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(label);
    lv_label_set_text_static(label, "");
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(label, 1);
    return emp_style_apply(label, style);
}

static emp_result_t add_row(emp_select_t *select, lv_obj_t *body)
{
    lv_obj_t *row = lv_obj_create(body);
    if (row == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(row);
    lv_obj_set_scrollable(row, false);
    lv_obj_set_click_focusable(row, false); /* The focus stays in the panel. */
    lv_obj_set_press_lock(row, false);      /* A press that ends on a different row is no click. */
    if (lv_obj_add_event_cb(row, press_row, LV_EVENT_PRESSED, select) == NULL ||
        lv_obj_add_event_cb(row, click_row, LV_EVENT_CLICKED, select) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_result_t result = emp_style_apply(row, &row_style);
    if (result == EMP_OK) {
        result = emp_style_apply(row, &row_sizes[select->size]);
    }
    if (result == EMP_OK) {
        result = add_label(row, &mark_style);
    }
    return result == EMP_OK ? add_label(row, &text_style) : result;
}

static emp_result_t add_body(emp_select_t *select, lv_obj_t *panel)
{
    lv_obj_t *body = lv_obj_create(panel);
    if (body == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(body);
    lv_obj_set_clickable(body, false);
    lv_obj_set_scroll_dir(body, LV_DIR_VER);
    if (lv_obj_add_event_cb(body, report_content, LV_EVENT_GET_SELF_SIZE, select) == NULL ||
        lv_obj_add_event_cb(body, scroll, LV_EVENT_SCROLL, select) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_result_t result = emp_style_apply(body, &body_style);
    if (result == EMP_OK) {
        result = emp_style_apply_part(body, LV_PART_SCROLLBAR, &scrollbar_style);
    }
    const uint32_t row_count = LV_MIN(select->item_count, (uint32_t)EMP_SELECT_SLOT_COUNT);
    for (uint32_t i = 0; i < row_count && result == EMP_OK; i++) {
        select->slot_items[i] = EMP_NO_INDEX;
        result = add_row(select, body);
    }
    return result;
}

static emp_result_t add_panel(emp_select_t *select)
{
    lv_obj_t *panel = lv_obj_create(select->overlay);
    if (panel == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(panel);
    lv_obj_set_scrollable(panel, false);
    if (lv_obj_add_event_cb(panel, handle_key, LV_EVENT_KEY, select) == NULL ||
        lv_obj_add_event_cb(panel, click_panel, LV_EVENT_CLICKED, select) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_result_t result = emp_style_apply(panel, &panel_style);
    if (result == EMP_OK) {
        result = emp_component_join_focus(panel);
    }
    return result == EMP_OK ? add_body(select, panel) : result;
}

/* forget_list needs both the display event and the style of the select, thus it comes last. */
static emp_result_t watch_overlay(emp_select_t *select, lv_obj_t *overlay)
{
    const lv_event_code_t before = (lv_event_code_t)((unsigned int)LV_EVENT_DELETE | (unsigned int)LV_EVENT_PREPROCESS);
    lv_display_t *display = lv_obj_get_display(overlay);
    const emp_result_t result = emp_style_apply(select->widget, &open_style);
    if (result != EMP_OK) {
        return result;
    }
    if (lv_display_add_event_cb(display, follow_select, LV_EVENT_REFR_START, select) == NULL) {
        (void)emp_style_remove(select->widget, &open_style); /* The first error is the result. */
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    if (lv_obj_add_event_cb(overlay, forget_list, before, select) == NULL) {
        (void)lv_display_remove_event_cb_with_user_data(display, follow_select, select);
        (void)emp_style_remove(select->widget, &open_style);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    select->overlay = overlay;
    return EMP_OK;
}

static emp_result_t set_up(emp_select_t *select, lv_obj_t *overlay)
{
    select->place = (lv_area_t){0};
    select->row_height = 0;
    select->active = select->selected != EMP_NO_INDEX ? select->selected : 0U;
    select->pressed = EMP_NO_INDEX;
    select->search.length = 0;
    emp_result_t result = emp_style_apply(overlay, &overlay_style);
    if (result == EMP_OK) {
        result = watch_overlay(select, overlay);
    }
    if (result == EMP_OK) {
        result = add_panel(select);
    }
    if (result == EMP_OK) {
        result = emp_component_join_focus(overlay);
    }
    if (result != EMP_OK) {
        return result;
    }
    update_place(select);
    lv_group_focus_obj(panel_of(select));
    return lv_obj_add_event_cb(overlay, close_after_tab, LV_EVENT_FOCUSED, select) != NULL ? EMP_OK
                                                                                           : EMP_ERROR_OUT_OF_MEMORY;
}

void emp_select_open(emp_select_t *select)
{
    if (select->overlay != NULL || select->item_count == 0U) {
        return;
    }
    /* The overlay adds a callback to its owner. LVGL 9.6.1 reads released memory if a widget gets a new callback and is
     * deleted in the same event of this widget. The app can delete the select in the event that opens the list, thus the
     * owner is the arrow. */
    lv_obj_t *overlay = emp_overlay_create(select->arrow != NULL ? select->arrow : select->widget);
    emp_result_t result = overlay != NULL ? set_up(select, overlay) : EMP_ERROR_OUT_OF_MEMORY;
    if (result == EMP_OK) {
        /* The select loses the focus here. A callback of the app can delete it, and the result is then EMP_OK. */
        result = emp_overlay_open(overlay, dismiss, select);
    }
    if (result != EMP_OK) {
        lv_obj_delete(overlay); /* It can be NULL. */
        emp_log(EMP_LOG_ERROR, "The list of a select cannot open: %s.", emp_result_text(result));
    }
}

void emp_select_close(const emp_select_t *select)
{
    lv_obj_delete(select->overlay); /* NULL: the list is closed. */
}

void emp_select_show_selected(emp_select_t *select)
{
    if (select->overlay != NULL) {
        show_rows(select);
    }
}
