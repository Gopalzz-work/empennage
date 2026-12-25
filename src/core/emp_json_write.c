#include <emp_internal/json.h>
#include <emp_internal/memory.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

enum { FIRST_CAPACITY = 256 };

emp_json_writer_t emp_json_writer_open(size_t limit)
{
    return (emp_json_writer_t){.limit = limit, .result = EMP_OK};
}

emp_result_t emp_json_writer_result(const emp_json_writer_t *writer)
{
    return writer->result;
}

/* Makes space for more bytes and the terminator. Returns false after an error. */
static bool reserve(emp_json_writer_t *writer, size_t size)
{
    if (writer->result != EMP_OK) {
        return false;
    }
    if (size > writer->limit - writer->length) {
        writer->result = EMP_ERROR_LIMIT_REACHED;
        return false;
    }
    const size_t needed = writer->length + size + 1U;
    if (needed <= writer->capacity) {
        return true;
    }
    /* Two times the old size, but not more than the limit needs */
    size_t capacity = writer->capacity < FIRST_CAPACITY ? FIRST_CAPACITY : writer->capacity;
    capacity = capacity <= writer->limit / 2U ? capacity * 2U : writer->limit + 1U;
    if (capacity < needed) {
        capacity = needed;
    }
    char *text = emp_realloc(writer->text, capacity);
    if (text == NULL) {
        writer->result = EMP_ERROR_OUT_OF_MEMORY;
        return false;
    }
    writer->text = text;
    writer->capacity = capacity;
    return true;
}

static void add(emp_json_writer_t *writer, const char *text, size_t length)
{
    if (reserve(writer, length)) {
        (void)memcpy(writer->text + writer->length, text, length);
        writer->length += length;
        writer->text[writer->length] = '\0';
    }
}

/* Writes the comma before an item. */
static void start_item(emp_json_writer_t *writer)
{
    if (writer->needs_comma) {
        add(writer, ",", 1);
    }
    writer->needs_comma = true;
}

static void open_group(emp_json_writer_t *writer, const char *bracket)
{
    start_item(writer);
    add(writer, bracket, 1);
    writer->needs_comma = false;
}

static void close_group(emp_json_writer_t *writer, const char *bracket)
{
    add(writer, bracket, 1);
    writer->needs_comma = true;
}

void emp_json_write_object(emp_json_writer_t *writer)
{
    open_group(writer, "{");
}

void emp_json_write_object_end(emp_json_writer_t *writer)
{
    close_group(writer, "}");
}

void emp_json_write_array(emp_json_writer_t *writer)
{
    open_group(writer, "[");
}

void emp_json_write_array_end(emp_json_writer_t *writer)
{
    close_group(writer, "]");
}

/* Writes the characters before the first one that needs an escape. Returns their number of bytes. */
static size_t add_plain(emp_json_writer_t *writer, const char *text, size_t length)
{
    size_t size = 0;
    while (size < length) {
        const unsigned char first = (unsigned char)text[size];
        const size_t character = emp_json_character_size(text + size, length - size);
        if (character == 0U || first < 0x20U || first == '"' || first == '\\') {
            break;
        }
        size += character;
    }
    if (size > 0U) {
        add(writer, text, size);
    }
    return size;
}

static void add_text(emp_json_writer_t *writer, const char *text)
{
    const size_t length = strlen(text);
    add(writer, "\"", 1);
    size_t at = 0;
    while (at < length) {
        at += add_plain(writer, text + at, length - at);
        if (at == length) {
            break;
        }
        const unsigned char character = (unsigned char)text[at];
        if (character >= 0x80U) {
            add(writer, "\xEF\xBF\xBD", 3); /* U+FFFD */
        } else if (character == '"' || character == '\\') {
            const char escape[2] = {'\\', (char)character};
            add(writer, escape, sizeof(escape));
        } else {
            char escape[8];
            (void)snprintf(escape, sizeof(escape), "\\u%04X", (unsigned int)character);
            add(writer, escape, 6);
        }
        at++;
    }
    add(writer, "\"", 1);
}

void emp_json_write_key(emp_json_writer_t *writer, const char *key)
{
    start_item(writer);
    add_text(writer, key);
    add(writer, ":", 1);
    writer->needs_comma = false;
}

void emp_json_write_text(emp_json_writer_t *writer, const char *text)
{
    start_item(writer);
    add_text(writer, text != NULL ? text : "");
}

void emp_json_write_value(emp_json_writer_t *writer, const char *json, size_t length)
{
    start_item(writer);
    add(writer, json, length);
}

void emp_json_write_number(emp_json_writer_t *writer, double number)
{
    if (!isfinite(number)) {
        emp_json_write_null(writer);
        return;
    }
    char text[32];
    static const double integer_max = 1e15; /* A double contains each integer up to this value. */
    const bool is_integer = fabs(number) <= integer_max && floor(number) == number;
    (void)snprintf(text, sizeof(text), is_integer ? "%.0f" : "%.9g", number);
    /* The language of the system can select a different decimal point. */
    char *point = strchr(text, ',');
    if (point != NULL) {
        *point = '.';
    }
    emp_json_write_value(writer, text, strlen(text));
}

void emp_json_write_bool(emp_json_writer_t *writer, bool value)
{
    emp_json_write_value(writer, value ? "true" : "false", value ? 4 : 5);
}

void emp_json_write_null(emp_json_writer_t *writer)
{
    emp_json_write_value(writer, "null", 4);
}

void emp_json_write_base64(emp_json_writer_t *writer, const uint8_t *data, size_t size)
{
    static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    start_item(writer);
    add(writer, "\"", 1);
    for (size_t at = 0; at < size && writer->result == EMP_OK; at += 3U) {
        const size_t count = size - at < 3U ? size - at : 3U;
        const uint32_t bits = (uint32_t)data[at] << 16U | (count > 1U ? (uint32_t)data[at + 1U] << 8U : 0U) |
                              (count > 2U ? (uint32_t)data[at + 2U] : 0U);
        const char group[4] = {
            digits[bits >> 18U],
            digits[bits >> 12U & 63U],
            count > 1U ? digits[bits >> 6U & 63U] : '=',
            count > 2U ? digits[bits & 63U] : '=',
        };
        add(writer, group, sizeof(group));
    }
    add(writer, "\"", 1);
}
