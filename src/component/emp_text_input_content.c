/* The content of a text input: the text, the cursor and the selection. It knows no widget. */

#include "text_input_private.h"

#include <emp_internal/memory.h>
#include <emp_internal/utf8.h>

#include <string.h>

/* The bytes of the text are behind the struct. */
struct emp_text_block {
    size_t users;
    size_t capacity; /* bytes, with the terminator */
};

/* --- Blocks --- */

static char *bytes_of(emp_text_block_t *block)
{
    return (char *)(block + 1);
}

const char *emp_text_block_text(const emp_text_block_t *block)
{
    return block != NULL ? (const char *)(block + 1) : "";
}

void emp_text_block_release(emp_text_block_t *block)
{
    if (block == NULL) {
        return;
    }
    block->users--;
    if (block->users == 0U) {
        emp_free(block);
    }
}

emp_text_block_t *emp_content_hold(const emp_content_t *content)
{
    if (content->block != NULL) {
        content->block->users++;
    }
    return content->block;
}

/* Makes the block ready for a text of this length. The old text stays in it. */
static emp_result_t reserve(emp_content_t *content, size_t length)
{
    emp_text_block_t *old = content->block;
    if (old != NULL && old->users == 1U && length < old->capacity) {
        return EMP_OK;
    }
    const size_t needed = length > content->length ? length : content->length;
    if (needed > SIZE_MAX / 4U) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    /* The additional space prevents an allocation for each typed character. */
    const size_t capacity = needed + needed / 2U + 32U;
    emp_text_block_t *block = emp_alloc(sizeof(*block) + capacity);
    if (block == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    *block = (emp_text_block_t){.users = 1, .capacity = capacity};
    (void)memcpy(bytes_of(block), emp_content_text(content), content->length + 1U);
    content->block = block;
    emp_text_block_release(old);
    return EMP_OK;
}

/* --- Characters --- */

static bool is_inside_character(char byte)
{
    return ((uint8_t)byte & 0xC0U) == 0x80U;
}

static size_t count_characters(const char *text, size_t length)
{
    size_t count = 0;
    for (size_t i = 0; i < length && text[i] != '\0'; i++) {
        count += is_inside_character(text[i]) ? 0U : 1U;
    }
    return count;
}

/* Writes the bytes of one character. key has the form of emp_next_character. */
static size_t put(char *target, size_t used, uint32_t key)
{
    size_t end = used;
    for (uint32_t bytes = key; bytes != 0U; bytes >>= 8U) { /* 4 bytes or fewer */
        if (target != NULL) {
            target[end] = (char)(uint8_t)(bytes & 0xFFU);
        }
        end++;
    }
    return end;
}

/* Writes the text for one line, up to limit characters and without a terminator. text_input.h has the rules. Returns the
 * number of bytes, and count receives the number of characters. If target is NULL, it only counts.
 * The result is never longer than the part of the text that the function read already. Thus target can be the start of a
 * text that contains the source. */
static size_t clean(const char *text, size_t limit, char *target, size_t *count)
{
    const uint8_t *position = (const uint8_t *)text;
    size_t used = 0;
    size_t line_ends = 0; /* They become spaces only if a character follows. */
    *count = 0;
    while (*position != 0U && *count < limit) {
        uint32_t key = 0;
        const uint32_t character = emp_next_character(&position, &key);
        if (character == '\r' || character == '\n') {
            position += character == '\r' && *position == (uint8_t)'\n' ? 1 : 0;
            line_ends++;
            continue;
        }
        if (character != '\t' && emp_is_control_character(character)) {
            continue;
        }
        for (; line_ends > 0U && *count < limit; line_ends--) {
            used = put(target, used, ' ');
            (*count)++;
        }
        if (*count < limit) {
            used = put(target, used, character == '\t' ? (uint32_t)' ' : key);
            (*count)++;
        }
    }
    return used;
}

/* --- Read --- */

const char *emp_content_text(const emp_content_t *content)
{
    return emp_text_block_text(content->block);
}

bool emp_content_has_selection(const emp_content_t *content)
{
    return content->cursor != content->anchor;
}

void emp_content_selection(const emp_content_t *content, size_t *start, size_t *end)
{
    const bool is_forward = content->anchor < content->cursor;
    *start = is_forward ? content->anchor : content->cursor;
    *end = is_forward ? content->cursor : content->anchor;
}

size_t emp_content_next(const emp_content_t *content, size_t position)
{
    if (content->block == NULL) {
        return 0;
    }
    const char *text = emp_content_text(content);
    size_t next = position;
    if (next < content->length) {
        next++;
    }
    while (next < content->length && is_inside_character(text[next])) {
        next++;
    }
    return next;
}

size_t emp_content_previous(const emp_content_t *content, size_t position)
{
    if (content->block == NULL) {
        return 0;
    }
    const char *text = emp_content_text(content);
    size_t previous = position;
    if (previous > 0U) {
        previous--;
    }
    while (previous > 0U && is_inside_character(text[previous])) {
        previous--;
    }
    return previous;
}

/* --- Change --- */

void emp_content_move(emp_content_t *content, size_t position, bool extend)
{
    content->cursor = position;
    if (!extend) {
        content->anchor = position;
    }
}

emp_result_t emp_content_set(emp_content_t *content, const char *text)
{
    size_t count = 0;
    const size_t length = clean(text, SIZE_MAX, NULL, &count);
    if (content->max_length > 0U && count > content->max_length) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    const bool is_at_end = content->cursor == content->length;
    const size_t before_cursor = count_characters(emp_content_text(content), content->cursor);
    /* If text is a part of the old text, the new text is not longer. The block then stays, or a callback holds it. */
    const emp_result_t result = reserve(content, length);
    if (result != EMP_OK) {
        return result;
    }
    char *bytes = bytes_of(content->block);
    (void)clean(text, SIZE_MAX, bytes, &count); /* The length is known already. */
    bytes[length] = '\0';
    content->length = length;
    size_t cursor = is_at_end ? length : 0U;
    for (size_t i = 0; i < before_cursor && cursor < length; i++) {
        cursor = emp_content_next(content, cursor);
    }
    emp_content_move(content, cursor, false);
    return EMP_OK;
}

/* Replaces the bytes from start to end. text is not a part of the content. */
static emp_result_t replace(emp_content_t *content, size_t start, size_t end, const char *text, size_t limit)
{
    size_t count = 0;
    const size_t added = clean(text, limit, NULL, &count);
    const size_t length = content->length - (end - start) + added;
    const emp_result_t result = reserve(content, length);
    if (result != EMP_OK) {
        return result;
    }
    char *bytes = bytes_of(content->block);
    (void)memmove(bytes + start + added, bytes + end, content->length - end + 1U);
    (void)clean(text, limit, bytes + start, &count); /* The length is known already. */
    content->length = length;
    content->changes++;
    emp_content_move(content, start + added, false);
    return EMP_OK;
}

emp_result_t emp_content_insert(emp_content_t *content, const char *text)
{
    size_t start = 0;
    size_t end = 0;
    emp_content_selection(content, &start, &end);
    const char *old = emp_content_text(content);
    const size_t kept = count_characters(old, content->length) - count_characters(old + start, end - start);
    const size_t room = content->max_length > 0U ? content->max_length - kept : SIZE_MAX;
    size_t count = 0;
    (void)clean(text, room, NULL, &count);
    return count > 0U ? replace(content, start, end, text, room) : EMP_OK;
}

emp_result_t emp_content_erase(emp_content_t *content, bool forward)
{
    size_t start = 0;
    size_t end = 0;
    emp_content_selection(content, &start, &end);
    if (start == end) {
        start = forward ? start : emp_content_previous(content, start);
        end = forward ? emp_content_next(content, end) : end;
    }
    return start != end ? replace(content, start, end, "", 0) : EMP_OK;
}
