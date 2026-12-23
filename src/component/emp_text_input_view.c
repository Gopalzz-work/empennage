/* The view of a text input: a child inside the padding that draws the line, the selection and the cursor. LVGL cuts the
 * line at the edges of the view. */

#include "text_input_private.h"

#include <emp_internal/utf8.h>
#include <empennage/display.h>

enum { BLINK_TIME = 500 }; /* milliseconds */

/* The facts that decide the width of a character */
typedef struct line_font {
    const lv_font_t *font;
    int32_t letter_space;
} line_font_t;

/* --- Measure --- */

/* Returns the width of the character at the start of text and moves text behind it. LVGL uses the same values when it
 * draws the line. */
static int32_t next_width(const line_font_t *font, const uint8_t **text)
{
    uint32_t key = 0;
    const uint32_t character = emp_next_character(text, &key);
    const uint8_t *behind = *text;
    const uint32_t next = *behind != 0U ? emp_next_character(&behind, &key) : 0U;
    const int32_t width = lv_font_get_glyph_width(font->font, character, next);
    return width > 0 ? width + font->letter_space : 0;
}

/* Returns the distance from the start of the text to this position. */
static int32_t distance(const line_font_t *font, const char *text, size_t position)
{
    const uint8_t *start = (const uint8_t *)text;
    const uint8_t *current = start;
    int32_t x = 0;
    while (*current != 0U && current < start + position) {
        x += next_width(font, &current);
    }
    return x;
}

static line_font_t font_of(const lv_obj_t *view)
{
    return (line_font_t){
        .font = lv_obj_get_style_text_font(view, LV_PART_MAIN),
        .letter_space = lv_obj_get_style_text_letter_space(view, LV_PART_MAIN),
    };
}

static int32_t cursor_width(const lv_obj_t *view)
{
    const int32_t width = (int32_t)(emp_display_scale(lv_obj_get_display(view)) + 0.5f);
    return width > 1 ? width : 1;
}

size_t emp_text_view_position(const text_input_t *input, int32_t x)
{
    if (input->view == NULL) {
        return input->content.cursor;
    }
    lv_area_t area;
    lv_obj_get_coords(input->view, &area);
    const line_font_t font = font_of(input->view);
    const uint8_t *start = (const uint8_t *)emp_content_text(&input->content);
    const uint8_t *current = start;
    int32_t left = area.x1 + input->text_x;
    while (*current != 0U) {
        const uint8_t *next = current;
        const int32_t width = next_width(&font, &next);
        if (x < left + width / 2) {
            break;
        }
        left += width;
        current = next;
    }
    return (size_t)(current - start);
}

/* --- Place --- */

/* The place of a line that is shorter than the view. free_width is negative for a longer line. */
static int32_t aligned_x(const lv_obj_t *view, int32_t free_width)
{
    if (free_width <= 0) {
        return 0;
    }
    switch (lv_obj_get_style_text_align(view, LV_PART_MAIN)) {
    case LV_TEXT_ALIGN_RIGHT:
        return free_width;
    case LV_TEXT_ALIGN_CENTER:
        return free_width / 2;
    default:
        return 0;
    }
}

/* Scrolls a long line as little as possible until the cursor is visible. Without the focus, the user sees the start. */
static int32_t place_text(const text_input_t *input, int32_t text_width, int32_t cursor_x, bool focused)
{
    const int32_t view_width = lv_obj_get_width(input->view);
    const int32_t free_width = view_width - text_width - cursor_width(input->view);
    if (free_width >= 0 || !focused) {
        return aligned_x(input->view, free_width);
    }
    int32_t x = input->text_x;
    if (x < -cursor_x) {
        x = -cursor_x; /* The cursor is at the left edge. */
    }
    const int32_t rightmost = view_width - cursor_width(input->view) - cursor_x;
    if (x > rightmost) {
        x = rightmost; /* The cursor is at the right edge. */
    }
    return x < free_width ? free_width : x;
}

/* --- Draw --- */

static void draw_area(lv_layer_t *layer, const lv_area_t *area, lv_color_t color, lv_opa_t opacity)
{
    lv_draw_rect_dsc_t rectangle;
    lv_draw_rect_dsc_init(&rectangle);
    rectangle.bg_color = color;
    rectangle.bg_opa = opacity;
    lv_draw_rect(layer, &rectangle, area);
}

static void draw_line(lv_layer_t *layer, lv_draw_label_dsc_t *line, const char *text, int32_t width, lv_point_t start)
{
    line->text = text;
    line->align = LV_TEXT_ALIGN_LEFT;
    line->flag = LV_TEXT_FLAG_EXPAND;
    line->text_size = (lv_point_t){.x = width, .y = lv_font_get_line_height(line->font)};
    const lv_area_t area = {start.x, start.y, start.x + width - 1, start.y + line->text_size.y - 1};
    lv_draw_label(layer, line, &area);
}

static void draw_selection(lv_layer_t *layer, const text_input_t *input, const line_font_t *font, lv_point_t start,
                           int32_t height)
{
    size_t first = 0;
    size_t last = 0;
    lv_color32_t color = {0};
    emp_content_selection(&input->content, &first, &last);
    if (emp_color_resolve((emp_color_t)EMP_SELECTION, &color) != EMP_OK) {
        return;
    }
    const char *text = emp_content_text(&input->content);
    const lv_area_t area = {start.x + distance(font, text, first), start.y,
                            start.x + distance(font, text, last) - 1, start.y + height - 1};
    draw_area(layer, &area, lv_color_make(color.red, color.green, color.blue), color.alpha);
}

static void draw_placeholder(lv_layer_t *layer, const text_input_t *input, const line_font_t *font,
                             const lv_draw_label_dsc_t *line, lv_point_t start)
{
    const char *text = emp_content_text(&input->placeholder);
    const int32_t width = distance(font, text, input->placeholder.length);
    lv_color32_t color = {0};
    if (width == 0 || emp_color_resolve((emp_color_t)EMP_MUTED_FOREGROUND, &color) != EMP_OK) {
        return;
    }
    lv_draw_label_dsc_t muted_line = *line; /* It keeps the opacity of a disabled component. */
    muted_line.color = lv_color_make(color.red, color.green, color.blue);
    const int32_t free_width = lv_obj_get_width(input->view) - width - cursor_width(input->view);
    draw_line(layer, &muted_line, text, width, (lv_point_t){start.x + aligned_x(input->view, free_width), start.y});
}

static void draw(lv_event_t *event)
{
    text_input_t *input = lv_event_get_user_data(event);
    const lv_obj_t *view = lv_event_get_current_target_obj(event);
    const lv_obj_t *widget = lv_obj_get_parent(view);
    lv_layer_t *layer = lv_event_get_layer(event);
    const bool focused = lv_obj_has_state(widget, LV_STATE_FOCUSED) && !lv_obj_has_state(widget, LV_STATE_DISABLED);

    lv_draw_label_dsc_t line;
    lv_draw_label_dsc_init(&line);
    line.base.layer = layer;
    lv_obj_init_draw_label_dsc(lv_event_get_current_target_obj(event), LV_PART_MAIN, &line);
    const line_font_t font = font_of(view);
    const int32_t height = lv_font_get_line_height(font.font);
    const char *text = emp_content_text(&input->content);
    const int32_t width = distance(&font, text, input->content.length);
    const int32_t cursor_x = distance(&font, text, input->content.cursor);

    lv_area_t area;
    lv_obj_get_coords(view, &area);
    const lv_point_t view_start = {area.x1, area.y1 + (lv_area_get_height(&area) - height) / 2};
    input->text_x = place_text(input, width, cursor_x, focused);
    const lv_point_t start = {view_start.x + input->text_x, view_start.y};

    if (input->content.length == 0U) {
        draw_placeholder(layer, input, &font, &line, view_start);
    }
    const bool has_selection = emp_content_has_selection(&input->content);
    if (focused && has_selection) {
        draw_selection(layer, input, &font, start, height);
    }
    draw_line(layer, &line, text, width, start);
    input->cursor_area = (lv_area_t){start.x + cursor_x, start.y, start.x + cursor_x + cursor_width(view) - 1,
                                     start.y + height - 1};
    if (focused && !has_selection && !input->cursor_hidden) {
        draw_area(layer, &input->cursor_area, line.color, line.opa);
    }
}

/* --- Cursor --- */

/* A timer and not an animation: an endless animation wakes the app for each frame. */
static void blink(lv_timer_t *timer)
{
    text_input_t *input = lv_timer_get_user_data(timer);
    if (input->view == NULL || emp_content_has_selection(&input->content) ||
        lv_obj_has_state(lv_obj_get_parent(input->view), LV_STATE_DISABLED)) {
        return; /* The cursor is not visible. */
    }
    input->cursor_hidden = !input->cursor_hidden;
    (void)lv_obj_invalidate_area(input->view, &input->cursor_area); /* It fails only if the area is not visible. */
}

void emp_text_view_refresh(text_input_t *input)
{
    input->cursor_hidden = false;
    if (input->blink != NULL) {
        lv_timer_reset(input->blink);
    }
    if (input->view != NULL) {
        (void)lv_obj_invalidate(input->view); /* It fails only if the view is not visible. */
    }
}

void emp_text_view_set_focus(text_input_t *input, bool focused)
{
    if (focused && input->blink == NULL) {
        input->blink = lv_timer_create(blink, BLINK_TIME, input); /* Without memory, the cursor does not blink. */
    } else if (!focused && input->blink != NULL) {
        lv_timer_delete(input->blink);
        input->blink = NULL;
    }
    emp_text_view_refresh(input);
}

/* --- Create and delete --- */

/* An app can delete the children of a component, for example with lv_obj_clean. */
static void forget_view(lv_event_t *event)
{
    text_input_t *input = lv_event_get_user_data(event);
    input->view = NULL;
}

emp_result_t emp_text_view_create(lv_obj_t *widget, text_input_t *input)
{
    static const emp_style_t style = {.name = "text input view", .w = EMP_FULL, .h = EMP_FULL};
    lv_obj_t *view = lv_obj_create(widget);
    if (view == NULL || lv_obj_add_event_cb(view, forget_view, LV_EVENT_DELETE, input) == NULL) {
        lv_obj_delete(view);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    input->view = view;
    lv_obj_remove_style_all(view);
    lv_obj_set_clickable(view, false);
    lv_obj_set_scrollable(view, false);
    if (lv_obj_add_event_cb(view, draw, LV_EVENT_DRAW_MAIN, input) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    return emp_style_apply(view, &style);
}

void emp_text_view_release(text_input_t *input)
{
    if (input->blink != NULL) {
        lv_timer_delete(input->blink);
        input->blink = NULL;
    }
    if (input->view != NULL) {
        (void)lv_obj_remove_event_cb(input->view, forget_view); /* It is always there. */
    }
}
