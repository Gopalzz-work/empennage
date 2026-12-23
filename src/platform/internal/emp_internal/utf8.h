/* Reads UTF-8 text from users, apps and other programs. Such text can be invalid. */

#ifndef EMP_INTERNAL_UTF8_H
#define EMP_INTERNAL_UTF8_H

#include <stdbool.h>
#include <stdint.h>

/* Reads one UTF-8 character and moves text behind it. Writes the key: the bytes of the character in one number, the first
 * byte in the lowest 8 bits. Returns the Unicode number. Returns 0 and moves one byte if the bytes are invalid. */
uint32_t emp_next_character(const uint8_t **text, uint32_t *key);

/* Also returns true for 0, thus for invalid bytes. Some numbers of control characters are values of lv_key_t. */
bool emp_is_control_character(uint32_t character);

#endif
