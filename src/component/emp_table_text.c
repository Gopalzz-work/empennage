/* The texts of a table. The header and the rows draw them without label widgets. */

#include "table_private.h"

#include <emp_internal/utf8.h>

#include <string.h>

/* --- Texts of the app --- */

void emp_table_clean_text(char *text)
{
    text[EMP_TABLE_TEXT_SIZE - 1] = '\0';
    const uint8_t *next = (const uint8_t *)text;
    size_t length = 0; /* It is never more than the number of bytes that the loop read. */
    while (*next != 0U) {
        const uint8_t *start = next;
        uint32_t key = 0;
        const uint32_t character = emp_next_character(&next, &key);
        if (character == 0U) {
            continue;
        }
        if (emp_is_control_character(character)) {
            text[length] = ' ';
            length++;
        } else {
            const size_t size = (size_t)(next - start);
            (void)memmove(&text[length], start, size);
            length += size;
        }
    }
    text[length] = '\0';
}

/* --- Height --- */

void emp_table_report_line(lv_event_t *event)
{
    const emp_table_t *table = lv_event_get_user_data(event);
    const lv_obj_t *line = lv_event_get_current_target_obj(event);
    /* One quarter of the text height is free above and below the text. */
    const int32_t height = lv_font_get_line_height(lv_obj_get_style_text_font(line, LV_PART_MAIN)) * 3 / 2;
    const int32_t border = lv_obj_get_style_space_top(line, LV_PART_MAIN) + lv_obj_get_style_space_bottom(line, LV_PART_MAIN);
    lv_point_t *size = lv_event_get_self_size_info(event);
    size->y = LV_MAX(size->y, LV_MIN(height, emp_table_row_height_max(table) - border));
}

/* --- Drawing --- */

/* The part of a text that fits into its column */
typedef struct fit {
    uint32_t length; /* bytes */
    int32_t width;
    bool is_cut;
} fit_t;

static const char dots[] = "...";

/* The text is valid UTF-8. */
static fit_t fit_text(const char *text, const lv_draw_label_dsc_t *look, int32_t space)
{
    const int32_t dots_width = 3 * (lv_font_get_glyph_width(look->font, '.', '.') + look->letter_space);
    const uint8_t *next = (const uint8_t *)text;
    uint32_t key = 0;
    int32_t width = 0;
    fit_t cut = {.is_cut = true};
    uint32_t character = emp_next_character(&next, &key);
    while (character != 0U) {
        const uint32_t length = (uint32_t)(next - (const uint8_t *)text); /* with this character */
        const uint32_t following = *next != 0U ? emp_next_character(&next, &key) : 0U;
        width += lv_font_get_glyph_width(look->font, character, following) + look->letter_space;
        if (width - look->letter_space > space) {
            return cut;
        }
        if (width + dots_width <= space) {
            cut.length = length;
            cut.width = width;
        }
        character = following;
    }
    return (fit_t){.length = (uint32_t)(next - (const uint8_t *)text), .width = width};
}

/* The table changes a text only between two frames, thus LVGL needs no copy of it. */
static void draw_part(lv_draw_label_dsc_t *look, const char *text, uint32_t length, const lv_area_t *line, int32_t x,
                      int32_t width)
{
    if (length == 0U || width <= 0) {
        return;
    }
    const lv_area_t place = {.x1 = x, .y1 = line->y1, .x2 = x + width - 1, .y2 = line->y2};
    look->text = text;
    look->text_length = length;
    look->text_size = (lv_point_t){.x = width, .y = lv_area_get_height(line)};
    lv_draw_label(look->base.layer, look, &place);
}

static void draw_text(lv_draw_label_dsc_t *look, const char *text, const lv_area_t *line, const lv_area_t *column,
                      emp_align_t align)
{
    const int32_t space = lv_area_get_width(column);
    const fit_t fit = fit_text(text, look, space);
    const int32_t dots_width = 3 * (lv_font_get_glyph_width(look->font, '.', '.') + look->letter_space);
    const int32_t rest = space - fit.width - (fit.is_cut ? dots_width : 0);
    if (rest < 0) {
        return; /* The column has no space for the dots. */
    }
    int32_t x = column->x1;
    if (align == EMP_CENTER) {
        x += rest / 2;
    } else if (align == EMP_END) {
        x += rest;
    }
    draw_part(look, text, fit.length, line, x, fit.width);
    if (fit.is_cut) {
        draw_part(look, dots, sizeof(dots) - 1U, line, x + fit.width, dots_width);
    }
}

void emp_table_draw_line(lv_event_t *event, const emp_table_t *table, const char *texts)
{
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    lv_draw_label_dsc_t look;
    lv_draw_label_dsc_init(&look);
    look.base.layer = lv_event_get_layer(event);
    lv_obj_init_draw_label_dsc(widget, LV_PART_MAIN, &look);
    look.align = LV_TEXT_ALIGN_LEFT;
    look.flag = LV_TEXT_FLAG_EXPAND; /* no line breaks */

    lv_area_t line;
    lv_obj_get_content_coords(widget, &line);
    const int32_t height = lv_font_get_line_height(look.font);
    line.y1 += (lv_area_get_height(&line) - height) / 2;
    line.y2 = line.y1 + height - 1;

    for (uint32_t i = 0; i < table->column_count; i++) {
        /* The app can delete the header or a part of it. */
        const lv_obj_t *cell = table->header != NULL ? lv_obj_get_child(table->header, (int32_t)i) : NULL;
        if (cell == NULL) {
            return;
        }
        lv_area_t column;
        lv_obj_get_content_coords(cell, &column);
        draw_text(&look, &texts[(size_t)i * EMP_TABLE_TEXT_SIZE], &line, &column, table->aligns[i]);
    }
}
