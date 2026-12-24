/* Sheets: the LVGL styles for a list of styles at one display scale. Widgets with equal keys share a sheet. */

#include "style_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/memory.h>

#include <math.h>

static emp_sheet_t *first_sheet;

emp_sheet_t *emp_sheet_first(void)
{
    return first_sheet;
}

int32_t emp_pixels(const emp_sheet_key_t *key, float logical_pixels)
{
    return (int32_t)lroundf(emp_number(logical_pixels) * key->scale);
}

int32_t emp_steps(const emp_sheet_key_t *key, float steps)
{
    return emp_pixels(key, emp_number(steps) * emp_token_spacing());
}

/* memcmp cannot compare keys, because a key has bytes between its members. */
static bool are_keys_equal(const emp_sheet_key_t *first, const emp_sheet_key_t *second)
{
    if (first->style_count != second->style_count || first->scale != second->scale ||
        first->width_blocks != second->width_blocks || first->is_main_part != second->is_main_part ||
        !emp_text_equal(first->inherited, second->inherited)) {
        return false;
    }
    for (size_t i = 0; i < first->style_count; i++) {
        if (first->styles[i] != second->styles[i]) {
            return false;
        }
    }
    return true;
}

/* The LVGL style of the block has no values. */
static void fill_block(emp_sheet_t *sheet, emp_sheet_block_t *block)
{
    emp_style_values_t values;
    emp_style_join(&sheet->key, block->states, &values);
    emp_write_space(&sheet->key, &values, &block->style);
    emp_write_look(&sheet->key, &values, &block->style);
    emp_write_text(&sheet->key, &values, &block->style);
    emp_write_layout(&sheet->key, &values, block);
    emp_write_motion(&values, block);
    if (block->states == LV_STATE_DEFAULT) {
        sheet->text = emp_text_join(sheet->key.inherited, &values);
    }
}

bool emp_sheet_refill(emp_sheet_t *sheet)
{
    bool has_equal_shape = true;
    for (size_t i = 0; i < sheet->block_count; i++) {
        emp_sheet_block_t *block = &sheet->blocks[i];
        lv_style_t old = block->style; /* It takes the memory of the values. The widgets keep the address of the style. */
        lv_style_init(&block->style);
        fill_block(sheet, block);
        has_equal_shape = emp_style_has_equal_shape(&old, &block->style) && has_equal_shape;
        lv_style_reset(&old);
    }
    sheet->refresh_states = emp_sheet_refresh_states(sheet);
    return has_equal_shape;
}

emp_sheet_t *emp_sheet_get(const emp_sheet_key_t *key)
{
    for (emp_sheet_t *sheet = first_sheet; sheet != NULL; sheet = sheet->next) {
        if (are_keys_equal(&sheet->key, key)) {
            sheet->user_count++;
            return sheet;
        }
    }
    lv_state_t states[EMP_SHEET_BLOCKS_MAX];
    const size_t block_count = emp_style_state_list(key, states);
    emp_assert(block_count > 0U && block_count <= EMP_SHEET_BLOCKS_MAX, "A sheet has 1 to 16 blocks.");
    emp_sheet_t *sheet = emp_alloc_zeroed(1, sizeof(*sheet));
    if (sheet == NULL) {
        return NULL;
    }
    sheet->blocks = emp_alloc_zeroed(block_count, sizeof(*sheet->blocks));
    if (sheet->blocks == NULL) {
        emp_free(sheet);
        return NULL;
    }
    sheet->next = first_sheet;
    sheet->user_count = 1;
    sheet->key = *key;
    sheet->block_count = block_count;
    for (size_t i = 0; i < key->style_count; i++) {
        key->styles[i]->user_count++;
    }
    for (size_t i = 0; i < block_count; i++) {
        sheet->blocks[i].states = states[i];
        lv_style_init(&sheet->blocks[i].style);
    }
    first_sheet = sheet;
    for (size_t i = 0; i < block_count; i++) {
        fill_block(sheet, &sheet->blocks[i]);
    }
    sheet->refresh_states = emp_sheet_refresh_states(sheet);
    return sheet;
}

void emp_sheet_release(emp_sheet_t *sheet)
{
    sheet->user_count--;
    if (sheet->user_count > 0U) {
        return;
    }
    emp_sheet_t **place = &first_sheet;
    while (*place != NULL && *place != sheet) {
        place = &(*place)->next;
    }
    if (*place != NULL) {
        *place = sheet->next;
    }
    for (size_t i = 0; i < sheet->block_count; i++) {
        lv_style_reset(&sheet->blocks[i].style);
    }
    for (size_t i = 0; i < sheet->key.style_count; i++) {
        emp_shared_style_release(sheet->key.styles[i]);
    }
    emp_free(sheet->blocks);
    emp_free(sheet);
}

emp_sheet_block_t *emp_sheet_find_block(const emp_sheet_t *sheet, lv_state_t states, lv_style_prop_t property)
{
    emp_sheet_block_t *found = NULL;
    for (size_t i = 0; i < sheet->block_count; i++) {
        emp_sheet_block_t *block = &sheet->blocks[i];
        lv_style_value_t value;
        const bool applies = ((unsigned int)block->states & ~(unsigned int)states) == 0U;
        const bool has_property = property == LV_STYLE_PROP_INV ||
                                  lv_style_get_prop(&block->style, property, &value) == LV_STYLE_RES_FOUND;
        if (applies && has_property && (found == NULL || block->states > found->states)) {
            found = block;
        }
    }
    return found;
}
