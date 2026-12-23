/* Which blocks of the styles apply. Only the base blocks apply yet. Ticket #8 adds the window widths and the states. */

#include "style_private.h"

#include <string.h>

uint32_t emp_style_width_blocks(const lv_display_t *display)
{
    (void)display;
    return 0;
}

size_t emp_style_state_list(const emp_sheet_key_t *key, lv_state_t states[EMP_SHEET_BLOCKS_MAX])
{
    (void)key;
    states[0] = LV_STATE_DEFAULT;
    return 1;
}

void emp_style_join(const emp_sheet_key_t *key, lv_state_t states, emp_style_values_t *values)
{
    (void)states;
    (void)memset(values, 0, sizeof(*values));
    for (size_t i = 0; i < key->style_count; i++) {
        emp_style_replace(values, emp_style_get_block(&key->styles[i]->style, EMP_BLOCK_BASE));
    }
}
