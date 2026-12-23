/* A damaged font file returns an error. The address sanitizer build proves that no byte outside the file is read. */

#include "text_test.h"

#include <empennage/font.h>
#include <empennage/log.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct font_data {
    uint8_t *bytes;
    size_t size;
} font_data_t;

static uint32_t random_state = 1;

static uint32_t next_random(void)
{
    random_state = random_state * 1664525U + 1013904223U;
    return random_state >> 8;
}

static void ignore_log(emp_log_level_t level, const char *message, void *user_data)
{
    (void)level;
    (void)message;
    (void)user_data;
}

/* The copy has the exact size, thus the address sanitizer finds each read after its end. */
static uint8_t *copy_bytes(const uint8_t *bytes, size_t size)
{
    uint8_t *copy = malloc(size > 0U ? size : 1U);
    if (copy == NULL) {
        exit(1);
    }
    (void)memcpy(copy, bytes, size);
    return copy;
}

/* Adds the content from memory and from a file. */
static bool is_rejected(const uint8_t *bytes, size_t size)
{
    uint8_t *copy = copy_bytes(bytes, size);
    const bool data_rejected = emp_font_add(&(emp_font_desc_t){.family = "Damaged", .data = copy, .size = size}) ==
                               EMP_ERROR_BAD_FORMAT;
    free(copy); /* After an error, Empennage does not keep the data. */

    FILE *file = fopen("damaged.ttf", "wb");
    const bool written = file != NULL && fwrite(bytes, 1, size, file) == size;
    const bool closed = file != NULL && fclose(file) == 0;
    emp_check(written && closed, "the test writes the damaged file");
    const bool file_rejected =
        emp_font_add(&(emp_font_desc_t){.family = "Damaged", .path = "damaged.ttf"}) == EMP_ERROR_BAD_FORMAT;
    return data_rejected && file_rejected;
}

static void check_rejected(font_data_t font)
{
    emp_check(is_rejected(font.bytes, 0), "an empty file");
    for (size_t part = 0; part < 32U; part++) {
        /* The last 1 to 3 bytes can be padding, which a font does not need. */
        emp_check(is_rejected(font.bytes, 1U + (font.size - 5U) * part / 31U), "a truncated file");
    }

    uint8_t *noise = copy_bytes(font.bytes, font.size);
    for (size_t i = 0; i < font.size; i++) {
        noise[i] = (uint8_t)next_random();
    }
    emp_check(is_rejected(noise, font.size), "random bytes");
    (void)memcpy(noise, font.bytes, 4);
    emp_check(is_rejected(noise, font.size), "random bytes after a correct start");
    (void)memcpy(noise, "ttcf", 4);
    emp_check(is_rejected(noise, font.size), "random bytes that start like a font collection");
    free(noise);

    /* The last byte of the table list, and a byte in the middle of the file */
    const size_t table_count = font.bytes[5];
    const size_t places[] = {12U + table_count * 16U - 1U, font.size / 2U};
    for (size_t i = 0; i < 2U; i++) {
        font.bytes[places[i]] ^= 0x10U;
        emp_check(is_rejected(font.bytes, font.size), "one wrong bit");
        font.bytes[places[i]] ^= 0x10U;
    }
}

static uint32_t read_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16 | (uint32_t)bytes[2] << 8 | bytes[3];
}

/* Writes the correct checksum of each table, thus the damage gets past the first check. */
static void correct_checksums(uint8_t *bytes, size_t size)
{
    const size_t table_count = bytes[5];
    for (size_t i = 0; i < table_count; i++) {
        uint8_t *entry = bytes + 12U + i * 16U;
        const size_t offset = read_u32(entry + 8);
        const size_t length = read_u32(entry + 12);
        uint32_t sum = 0;
        for (size_t j = 0; j < length && offset + j < size; j++) {
            sum += (uint32_t)bytes[offset + j] << (24U - 8U * (j % 4U));
        }
        for (size_t j = 0; j < 4U; j++) {
            entry[4U + j] = (uint8_t)(sum >> (24U - 8U * j));
        }
    }
}

/* The font can be accepted or rejected. It must not stop the program or read outside the data. */
static void use_wrong_font(font_data_t font, uint32_t round)
{
    start_text_app(120, 40, 1.0f);
    uint8_t *copy = copy_bytes(font.bytes, font.size);
    const size_t tables_end = 12U + (size_t)copy[5] * 16U;
    for (uint32_t i = 0; i < 1U + round % 8U; i++) {
        copy[tables_end + next_random() % (font.size - tables_end)] = (uint8_t)next_random();
    }
    correct_checksums(copy, font.size);
    const emp_result_t result =
        emp_font_add(&(emp_font_desc_t){.family = "Wrong", .data = copy, .size = font.size, .fallback = true});
    emp_check(result == EMP_OK || result == EMP_ERROR_BAD_FORMAT, "a wrong font is accepted or rejected");
    (void)add_label("AB AV\xE4\xB8\xAD", get_font("Wrong", 100U + round % 9U * 100U, 20), 0, 0);
    emp_check(emp_test_run(10) == EMP_OK, "the app draws its text");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    free(copy);
}

int main(void)
{
    emp_log_set(ignore_log, NULL);
    static const struct {
        const char *name;
        uint32_t rounds;
    } fonts[] = {{"blocks-regular.ttf", 200}, {"symbols.otf", 200}, {"InterVariable.ttf", 10}};
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        font_data_t font = {0};
        font.bytes = read_file(font_path(fonts[i].name), &font.size);
        if (font.size < 512U) {
            return 1; /* read_file reported the reason. */
        }
        start_text_app(120, 40, 1.0f);
        check_rejected(font);
        emp_check(measure("A", get_font("Damaged", 400, 100)) == measure("A", get_font("Inter", 400, 100)),
                  "the app still has text");
        emp_check(emp_test_stop() == EMP_OK, "the test app stops");
        for (uint32_t round = 0; round < fonts[i].rounds; round++) {
            use_wrong_font(font, round);
        }
        free(font.bytes);
    }
    return emp_check_exit_code();
}
