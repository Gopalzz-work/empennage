/* A damaged font file is accepted or rejected. It must not stop the app, also if the app then uses the font. */

#include <emp_internal/core.h>
#include <emp_internal/text.h>
#include <empennage/font.h>
#include <empennage/log.h>
#include <stdlib.h>
#include <string.h>

int LLVMFuzzerInitialize(int *count, char ***arguments);
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

static const emp_config_t config = {.renderer = EMP_RENDERER_SOFTWARE};

static void ignore_log(emp_log_level_t level, const char *message, void *user_data)
{
    (void)level;
    (void)message;
    (void)user_data;
}

/* The target needs only LVGL and the text module, thus it does not call emp_start. */
int LLVMFuzzerInitialize(int *count, char ***arguments)
{
    (void)count;
    (void)arguments;
    emp_log_set(ignore_log, NULL);
    if (emp_core_start(&config) != EMP_OK) {
        abort();
    }
    emp_core_accept_calls(true);
    return 0;
}

static uint32_t read_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16 | (uint32_t)bytes[2] << 8 | bytes[3];
}

/* Writes the correct checksum of each table. Without this step, emp_font_add rejects almost all inputs at once. */
static void correct_checksums(uint8_t *bytes, size_t size)
{
    enum { HEADER = 12, ENTRY = 16, TABLES_MAX = 64 };
    const size_t table_count = size > HEADER ? ((size_t)bytes[4] << 8 | bytes[5]) : 0U;
    for (size_t i = 0; i < table_count && i < TABLES_MAX && HEADER + (i + 1U) * ENTRY <= size; i++) {
        uint8_t *entry = bytes + HEADER + i * ENTRY;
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

static void use_font(void)
{
    static const char text[] = "AB AV\xE4\xB8\xAD";
    const lv_font_t *font = NULL;
    if (emp_text_font("Fuzz", 400, 20, &font) != EMP_OK || font == NULL) {
        abort();
    }
    emp_placed_glyph_t glyphs[16];
    size_t count = 0;
    if (emp_text_shape(font, text, sizeof(text) - 1U, glyphs, sizeof(glyphs) / sizeof(glyphs[0]), &count) != EMP_OK) {
        abort();
    }
    for (size_t i = 0; i < count; i++) {
        emp_glyph_image_t image;
        if (glyphs[i].font != NULL) {
            (void)emp_text_glyph_image(glyphs[i].font, glyphs[i].glyph, EMP_GLYPH_GRAYSCALE, &image);
            (void)emp_text_glyph_image(glyphs[i].font, glyphs[i].glyph, EMP_GLYPH_SUBPIXEL_RGB, &image);
        }
    }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    /* The block has the exact size, thus the address sanitizer finds each read after its end. */
    uint8_t *copy = malloc(size > 0U ? size : 1U);
    if (copy == NULL) {
        return 0;
    }
    if (size > 0U) {
        (void)memcpy(copy, data, size);
    }
    correct_checksums(copy, size);
    if (emp_text_start(&config) != EMP_OK) {
        abort();
    }
    const emp_font_desc_t desc = {.family = "Fuzz", .data = copy, .size = size, .fallback = true};
    if (emp_font_add(&desc) == EMP_OK) {
        use_font();
    }
    emp_text_stop();
    free(copy);
    return 0;
}
