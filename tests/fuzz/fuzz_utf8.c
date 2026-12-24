/* The UTF-8 reader gets random bytes. It must move by 1 to 4 bytes, and it must not go past the terminator. */

#include <emp_internal/utf8.h>
#include <stdlib.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    /* The block has the exact size, thus the address sanitizer finds each read after the terminator. */
    uint8_t *text = malloc(size + 1U);
    if (text == NULL) {
        return 0;
    }
    if (size > 0U) {
        (void)memcpy(text, data, size);
    }
    text[size] = 0;
    const uint8_t *place = text;
    while (*place != 0U) {
        const uint8_t *start = place;
        uint32_t key = 0;
        const uint32_t character = emp_next_character(&place, &key);
        const size_t length = (size_t)(place - start);
        if (length < 1U || length > 4U || place > text + size || character > 0x10FFFFU ||
            (character == 0U && length != 1U)) {
            abort();
        }
        (void)emp_is_control_character(character);
    }
    free(text);
    return 0;
}
