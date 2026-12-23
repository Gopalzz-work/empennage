/* Reads a font file and finds damage. */

#include "font_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <limits.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#endif

enum {
    TABLE_ENTRY_SIZE = 16,
    TABLE_LIST_START = 12
};

uint16_t emp_read_u16(bytes_t bytes, size_t offset)
{
    if (offset >= bytes.size || bytes.size - offset < 2U) {
        return 0;
    }
    return (uint16_t)((bytes.data[offset] << 8) | bytes.data[offset + 1U]);
}

uint32_t emp_read_u32(bytes_t bytes, size_t offset)
{
    if (offset >= bytes.size || bytes.size - offset < 4U) {
        return 0;
    }
    return ((uint32_t)emp_read_u16(bytes, offset) << 16) | emp_read_u16(bytes, offset + 2U);
}

bytes_t emp_bytes_from(bytes_t bytes, size_t offset)
{
    if (offset >= bytes.size) {
        return (bytes_t){0};
    }
    return (bytes_t){.data = bytes.data + offset, .size = bytes.size - offset};
}

/* fopen of Windows does not accept UTF-8. */
static FILE *open_file(const char *path)
{
#ifdef _WIN32
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    if (length <= 0) {
        return NULL;
    }
    wchar_t *wide_path = emp_alloc_zeroed((size_t)length, sizeof(*wide_path));
    if (wide_path == NULL) {
        return NULL;
    }
    FILE *file = NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide_path, length) == length) {
        file = _wfopen(wide_path, L"rb");
    }
    emp_free(wide_path);
    return file;
#else
    return fopen(path, "rb");
#endif
}

static emp_result_t read_content(FILE *file, uint8_t **data, size_t *size)
{
    if (fseek(file, 0, SEEK_END) != 0) {
        return EMP_ERROR_FILE;
    }
    const long length = ftell(file);
    /* Linux opens a folder as a file. Its length is LONG_MAX. */
    if (length < 0 || length == LONG_MAX || fseek(file, 0, SEEK_SET) != 0) {
        return EMP_ERROR_FILE;
    }
    if (length == 0) {
        *size = 0;
        return EMP_OK;
    }
    uint8_t *content = emp_alloc((size_t)length);
    if (content == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    if (fread(content, 1, (size_t)length, file) != (size_t)length) {
        emp_free(content);
        return EMP_ERROR_FILE;
    }
    *data = content;
    *size = (size_t)length;
    return EMP_OK;
}

emp_result_t emp_font_file_read(const char *path, uint8_t **data, size_t *size)
{
    *data = NULL;
    *size = 0;
    FILE *file = open_file(path);
    if (file == NULL) {
        return EMP_ERROR_FILE;
    }
    const emp_result_t result = read_content(file, data, size);
    (void)fclose(file); /* The file was open for reading only. */
    return result;
}

static uint32_t make_tag(const char *tag)
{
    return emp_read_u32((bytes_t){.data = (const uint8_t *)tag, .size = 4}, 0);
}

/* Returns the bytes from the table list of the first font. A collection (ttcf) has several fonts. */
static bytes_t find_table_list(bytes_t file)
{
    return emp_read_u32(file, 0) == make_tag("ttcf") ? emp_bytes_from(file, emp_read_u32(file, 12)) : file;
}

bytes_t emp_font_file_table(bytes_t file, const char *tag)
{
    const bytes_t list = find_table_list(file);
    const uint32_t wanted = make_tag(tag);
    const uint16_t count = emp_read_u16(list, 4);
    for (size_t i = 0; i < count; i++) {
        const size_t entry = TABLE_LIST_START + i * TABLE_ENTRY_SIZE;
        if (emp_read_u32(list, entry) == wanted) {
            bytes_t table = emp_bytes_from(file, emp_read_u32(list, entry + 8U));
            const uint32_t size = emp_read_u32(list, entry + 12U);
            table.size = size < table.size ? size : table.size;
            return table;
        }
    }
    return (bytes_t){0};
}

/* The checksum is the sum of all 32-bit numbers. Zeros complete the last number. */
static uint32_t calculate_checksum(bytes_t table)
{
    uint32_t sum = 0;
    for (size_t i = 0; i < table.size; i++) {
        sum += (uint32_t)table.data[i] << (24U - 8U * (i % 4U));
    }
    return sum;
}

static bool is_table_correct(bytes_t file, bytes_t list, size_t entry)
{
    const uint32_t offset = emp_read_u32(list, entry + 8U);
    const uint32_t size = emp_read_u32(list, entry + 12U);
    if (offset > file.size || size > file.size - offset) {
        return false;
    }
    if (emp_read_u32(list, entry) == make_tag("head")) {
        return true; /* Many good fonts have a wrong checksum here. FreeType examines the values of this table. */
    }
    return calculate_checksum((bytes_t){.data = file.data + offset, .size = size}) == emp_read_u32(list, entry + 4U);
}

emp_result_t emp_font_file_check(bytes_t file, const char *name)
{
    const bytes_t list = find_table_list(file);
    const uint32_t format = emp_read_u32(list, 0);
    const uint16_t count = emp_read_u16(list, 4);
    if ((format != 0x00010000U && format != make_tag("OTTO") && format != make_tag("true")) || count == 0U ||
        list.size < TABLE_LIST_START + (size_t)count * TABLE_ENTRY_SIZE) {
        emp_log(EMP_LOG_ERROR, "%s is not a TrueType or OpenType font.", name);
        return EMP_ERROR_BAD_FORMAT;
    }
    for (size_t i = 0; i < count; i++) {
        const size_t entry = TABLE_LIST_START + i * TABLE_ENTRY_SIZE;
        if (!is_table_correct(file, list, entry)) {
            emp_log(EMP_LOG_ERROR, "%s is damaged: table %u of %u is not complete or has a wrong checksum.", name,
                    (unsigned)i + 1U, (unsigned)count);
            return EMP_ERROR_BAD_FORMAT;
        }
    }
    return EMP_OK;
}
