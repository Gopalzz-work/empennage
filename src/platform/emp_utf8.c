/* Reads UTF-8 text from users, apps and other programs. Such text can be invalid. */

#include <emp_internal/utf8.h>

enum { LAST_CHARACTER = 0x10FFFF };

/* Returns the number of bytes that follow the first byte of a UTF-8 character, and writes the bits of the first byte.
 * Returns -1 if the byte cannot be the first one. */
static int start_character(uint8_t byte, uint32_t *bits)
{
    if (byte < 0x80U) {
        *bits = byte;
        return 0;
    }
    if (byte >= 0xC2U && byte < 0xE0U) {
        *bits = byte & 0x1FU;
        return 1;
    }
    if (byte >= 0xE0U && byte < 0xF0U) {
        *bits = byte & 0x0FU;
        return 2;
    }
    if (byte >= 0xF0U && byte < 0xF5U) {
        *bits = byte & 0x07U;
        return 3;
    }
    return -1;
}

uint32_t emp_next_character(const uint8_t **text, uint32_t *key)
{
    static const uint32_t smallest[] = {0, 0x80, 0x800, 0x10000};
    const uint8_t *bytes = *text;
    *text = bytes + 1;
    uint32_t character = 0;
    *key = bytes[0];
    const int count = start_character(bytes[0], &character);
    if (count < 0) {
        return 0;
    }
    for (int i = 1; i <= count; i++) {
        if ((bytes[i] & 0xC0U) != 0x80U) { /* This is also true for the terminator. */
            return 0;
        }
        character = (character << 6U) | (bytes[i] & 0x3FU);
        *key |= (uint32_t)bytes[i] << (8U * (unsigned int)i);
    }
    const bool is_surrogate = character >= 0xD800U && character <= 0xDFFFU;
    if (character < smallest[count] || character > LAST_CHARACTER || is_surrogate) {
        return 0;
    }
    *text = bytes + count + 1;
    return character;
}

bool emp_is_control_character(uint32_t character)
{
    return character < 0x20U || (character >= 0x7FU && character < 0xA0U);
}
