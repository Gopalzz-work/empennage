/* Which blocks of the styles apply: the window widths, the states and their order. */

#include "style_private.h"

#include <empennage/display.h>

#include <math.h>
#include <string.h>

/* The states in the order of the spec: a later one is stronger. LVGL has a different order. */
static const struct {
    emp_style_block_t block;
    lv_state_t state;
} state_blocks[] = {
    {EMP_BLOCK_HOVER, LV_STATE_HOVERED},
    {EMP_BLOCK_FOCUS, LV_STATE_FOCUS_KEY}, /* LVGL sets it for the keyboard only, as :focus-visible in CSS. */
    {EMP_BLOCK_PRESSED, LV_STATE_PRESSED},
    {EMP_BLOCK_DISABLED, LV_STATE_DISABLED},
};

enum { STATE_BLOCK_COUNT = sizeof(state_blocks) / sizeof(state_blocks[0]) };

_Static_assert(EMP_SHEET_BLOCKS_MAX == 1 << STATE_BLOCK_COUNT, "A sheet has space for each combination of states.");

/* The width blocks, from the smallest width to the largest one */
static const struct {
    emp_style_block_t block;
    int32_t width; /* logical pixels */
} width_blocks[] = {
    {EMP_BLOCK_SM, EMP_WIDTH_SM},
    {EMP_BLOCK_MD, EMP_WIDTH_MD},
    {EMP_BLOCK_LG, EMP_WIDTH_LG},
};

enum { WIDTH_BLOCK_COUNT = sizeof(width_blocks) / sizeof(width_blocks[0]) };

uint32_t emp_style_width_blocks(const lv_display_t *display)
{
    const int32_t width = lv_display_get_horizontal_resolution(display);
    const float scale = emp_display_scale(display);
    uint32_t count = 0;
    /* The platform module also rounds the logical width to display pixels. A division can give a little less than the
     * limit. */
    while (count < WIDTH_BLOCK_COUNT && width >= (int32_t)lroundf((float)width_blocks[count].width * scale)) {
        count++;
    }
    return count;
}

static bool uses_block(const emp_sheet_key_t *key, emp_style_block_t block)
{
    /* A shared style has the value 0 in all bytes that are not set, also between the members. */
    emp_style_values_t empty;
    (void)memset(&empty, 0, sizeof(empty));
    for (size_t i = 0; i < key->style_count; i++) {
        if (memcmp(emp_style_get_block(&key->styles[i]->style, block), &empty, sizeof(empty)) != 0) {
            return true;
        }
    }
    return false;
}

size_t emp_style_state_list(const emp_sheet_key_t *key, lv_state_t states[EMP_SHEET_BLOCKS_MAX])
{
    states[0] = LV_STATE_DEFAULT;
    size_t count = 1;
    for (size_t i = 0; i < STATE_BLOCK_COUNT; i++) {
        if (uses_block(key, state_blocks[i].block)) {
            /* Each combination in the list also exists together with this state. */
            for (size_t k = 0; k < count; k++) {
                states[count + k] = (lv_state_t)((unsigned int)states[k] | (unsigned int)state_blocks[i].state);
            }
            count *= 2U;
        }
    }
    return count;
}

/* Joins one block of all styles. */
static void join_block(const emp_sheet_key_t *key, emp_style_block_t block, emp_style_values_t *values)
{
    for (size_t i = 0; i < key->style_count; i++) {
        emp_style_replace(values, emp_style_get_block(&key->styles[i]->style, block));
    }
}

void emp_style_join(const emp_sheet_key_t *key, lv_state_t states, emp_style_values_t *values)
{
    (void)memset(values, 0, sizeof(*values));
    join_block(key, EMP_BLOCK_BASE, values);
    for (size_t i = 0; i < key->width_blocks && i < WIDTH_BLOCK_COUNT; i++) {
        join_block(key, width_blocks[i].block, values);
    }
    for (size_t i = 0; i < STATE_BLOCK_COUNT; i++) {
        if (((unsigned int)states & (unsigned int)state_blocks[i].state) != 0U) {
            join_block(key, state_blocks[i].block, values);
        }
    }
}
