/* The letters that the user types into the open list of a select. */

#include "select_private.h"

#include <emp_internal/utf8.h>

/* After this time without a letter, the next letter starts a new search. */
enum { SEARCH_TIME = 1000 }; /* ms */

/* --- Upper and lower case --- */

/* A range of Latin letters in Unicode, where each capital letter comes before its small letter */
typedef struct pair_range {
    uint32_t first; /* a capital letter */
    uint32_t last;  /* a small letter */
} pair_range_t;

static const pair_range_t pair_ranges[] = {
    {0x0100, 0x012F}, {0x0132, 0x0137}, {0x0139, 0x0148}, {0x014A, 0x0177}, {0x0179, 0x017E}, {0x01CD, 0x01DC},
    {0x01DE, 0x01EF}, {0x01F8, 0x021F}, {0x0222, 0x0233}, {0x1E00, 0x1E95}, {0x1EA0, 0x1EFF},
};

/* Returns the small letter for a capital Latin letter, and each other character without a change. */
static uint32_t to_small(uint32_t character)
{
    const bool is_ascii = character >= 'A' && character <= 'Z';
    const bool is_latin_1 = character >= 0xC0U && character <= 0xDEU && character != 0xD7U; /* U+00D7 is a sign. */
    if (is_ascii || is_latin_1) {
        return character + 0x20U;
    }
    switch (character) { /* The small letter is in a different range. */
    case 0x0130:
        return 'i'; /* the capital I with a dot */
    case 0x0178:
        return 0x00FF;
    case 0x1E9E:
        return 0x00DF; /* the capital sharp s */
    default:
        break;
    }
    for (size_t i = 0; i < sizeof(pair_ranges) / sizeof(pair_ranges[0]); i++) {
        const pair_range_t *range = &pair_ranges[i];
        if (character >= range->first && character <= range->last && (character - range->first) % 2U == 0U) {
            return character + 1U;
        }
    }
    return character;
}

/* --- Search --- */

/* Compares the first length letters of the search with the start of the text. */
static bool starts_with(const char *text, const emp_select_search_t *search, uint32_t length)
{
    const uint8_t *next = (const uint8_t *)text;
    for (uint32_t i = 0; i < length; i++) {
        uint32_t key = 0;
        if (*next == 0U || to_small(emp_next_character(&next, &key)) != search->characters[i]) {
            return false;
        }
    }
    return true;
}

/* Searches all items one time. After the last item comes the first one. */
static uint32_t find_from(const emp_select_t *select, uint32_t start, uint32_t length)
{
    uint32_t item = start < select->item_count ? start : 0U;
    for (uint32_t i = 0; i < select->item_count; i++) {
        if (starts_with(select->items[item], &select->search, length)) {
            return item;
        }
        item = item + 1U < select->item_count ? item + 1U : 0U;
    }
    return EMP_NO_INDEX;
}

static bool is_one_letter(const emp_select_search_t *search)
{
    for (uint32_t i = 1; i < search->length; i++) {
        if (search->characters[i] != search->characters[0]) {
            return false;
        }
    }
    return true;
}

/* Reads the character of an LVGL key. Returns 0 for a key that is not a character. */
static uint32_t read_character(uint32_t key)
{
    const uint8_t bytes[] = {(uint8_t)(key & 0xFFU), (uint8_t)((key >> 8U) & 0xFFU), (uint8_t)((key >> 16U) & 0xFFU),
                             (uint8_t)((key >> 24U) & 0xFFU), 0U};
    const uint8_t *next = bytes;
    uint32_t same_key = 0;
    const uint32_t character = emp_next_character(&next, &same_key);
    return emp_is_control_character(character) ? 0U : character;
}

uint32_t emp_select_find(emp_select_t *select, uint32_t key)
{
    emp_select_search_t *search = &select->search;
    const uint32_t character = read_character(key);
    if (character == 0U) {
        return EMP_NO_INDEX;
    }
    if (lv_tick_elaps(search->time) > (uint32_t)SEARCH_TIME) {
        search->length = 0;
    }
    search->time = lv_tick_get();
    if (search->length == (uint32_t)EMP_SELECT_SEARCH_MAX) {
        return EMP_NO_INDEX;
    }
    search->characters[search->length] = to_small(character);
    search->length++;
    if (search->length == 1U) {
        return find_from(select, select->active + 1U, 1);
    }
    /* A longer text can still match the same item. */
    const uint32_t item = find_from(select, select->active, search->length);
    const bool must_step = item == EMP_NO_INDEX && is_one_letter(search);
    return must_step ? find_from(select, select->active + 1U, 1) : item;
}
