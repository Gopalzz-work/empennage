#include <emp_internal/json.h>

#include <stdio.h>
#include <string.h>

emp_json_t emp_json_open(const char *text, size_t length, size_t at, emp_json_failure_t *failure)
{
    return (emp_json_t){
        .text = text, .length = length, .failure = failure, .at = at, .start = at, .place = EMP_JSON_BEFORE_VALUE};
}

bool emp_json_fail(emp_json_failure_t *failure, emp_result_t result, size_t at, const char *message)
{
    failure->result = result;
    failure->at = at;
    (void)snprintf(failure->message, sizeof(failure->message), "%s", message);
    return false;
}

/* The next byte is wrong, or the text has no more bytes. */
static bool fail_here(emp_json_t *json, const char *message)
{
    return emp_json_fail(json->failure, EMP_ERROR_BAD_FORMAT, json->at,
                         json->at < json->length ? message : "The file ends too early.");
}

/* Returns the next byte, or 0 at the end of the text. */
static char peek(const emp_json_t *json)
{
    return json->at < json->length ? json->text[json->at] : '\0';
}

static void skip_space(emp_json_t *json)
{
    while (peek(json) == ' ' || peek(json) == '\t' || peek(json) == '\n' || peek(json) == '\r') {
        json->at++;
    }
}

/* --- Text --- */

/* Returns the number of bytes of the UTF-8 character at the start of the text, or 0 if it is not correct. */
static size_t character_size(const char *text, size_t length)
{
    const unsigned char first = (unsigned char)text[0];
    size_t size = 0;
    if (first < 0x80U) {
        size = 1;
    } else if (first >= 0xC2U && first <= 0xDFU) {
        size = 2;
    } else if (first >= 0xE0U && first <= 0xEFU) {
        size = 3;
    } else if (first >= 0xF0U && first <= 0xF4U) {
        size = 4;
    }
    if (size == 0U || size > length) {
        return 0;
    }
    for (size_t i = 1; i < size; i++) {
        if (((unsigned char)text[i] & 0xC0U) != 0x80U) {
            return 0;
        }
    }
    const unsigned char second = size > 1U ? (unsigned char)text[1] : 0U;
    const bool is_too_long = (first == 0xE0U && second < 0xA0U) || (first == 0xF0U && second < 0x90U);
    const bool is_surrogate = first == 0xEDU && second > 0x9FU;
    const bool is_too_large = first == 0xF4U && second > 0x8FU;
    return is_too_long || is_surrogate || is_too_large ? 0U : size;
}

/* Reads the 4 digits of an escape such as \u00E9. */
static bool read_hex(const char *text, size_t length, uint32_t *value)
{
    if (length < 6U || text[0] != '\\' || text[1] != 'u') {
        return false;
    }
    *value = 0;
    for (size_t i = 2; i < 6U; i++) {
        static const char digits[] = "0123456789abcdef0123456789ABCDEF";
        const char *digit = text[i] != '\0' ? strchr(digits, text[i]) : NULL;
        if (digit == NULL) {
            return false;
        }
        *value = *value << 4U | ((uint32_t)(digit - digits) & 0xFU);
    }
    return true;
}

/* Reads the escape at the start of the text. Returns its number of bytes, or 0 if it is not correct. */
static size_t read_escape(const char *text, size_t length, uint32_t *character)
{
    static const char names[] = "\"\\/bfnrt";
    static const char values[] = "\"\\/\b\f\n\r\t";
    const char *name = length > 1U && text[1] != '\0' ? strchr(names, text[1]) : NULL;
    if (name != NULL) {
        *character = (unsigned char)values[name - names];
        return 2;
    }
    uint32_t first = 0;
    if (!read_hex(text, length, &first)) {
        return 0;
    }
    *character = first;
    if (first < 0xD800U || first > 0xDFFFU) {
        return 6;
    }
    /* Two escapes together are one character above U+FFFF. */
    uint32_t second = 0;
    if (first > 0xDBFFU || !read_hex(text + 6, length - 6U, &second) || second < 0xDC00U || second > 0xDFFFU) {
        return 0;
    }
    *character = 0x10000U + ((first - 0xD800U) << 10U) + (second - 0xDC00U);
    return 12;
}

/* Checks a key or a string, and moves behind it. */
static bool read_text(emp_json_t *json)
{
    json->at++;
    while (json->at < json->length && peek(json) != '"') {
        const char *text = json->text + json->at;
        const size_t length = json->length - json->at;
        if ((unsigned char)text[0] < 0x20U) {
            return fail_here(json, "The quotation mark at the end is missing, or the text has a control character.");
        }
        uint32_t character = 1;
        const bool is_escape = text[0] == '\\';
        const size_t size = is_escape ? read_escape(text, length, &character) : character_size(text, length);
        if (size == 0U) {
            return fail_here(json, is_escape ? "This escape is not correct." : "This character is not correct UTF-8.");
        }
        if (character == 0U) {
            return fail_here(json, "The character U+0000 is not permitted.");
        }
        json->at += size;
    }
    if (json->at >= json->length) {
        return fail_here(json, "");
    }
    json->at++;
    return true;
}

/* Writes the character as UTF-8 and returns its number of bytes. */
static size_t write_character(uint32_t character, char bytes[4])
{
    if (character < 0x80U) {
        bytes[0] = (char)character;
        return 1;
    }
    const size_t size = character < 0x800U ? 2U : character < 0x10000U ? 3U : 4U;
    static const uint32_t marks[] = {0, 0, 0xC0U, 0xE0U, 0xF0U};
    for (size_t i = size - 1U; i > 0U; i--) {
        bytes[i] = (char)(unsigned char)(0x80U | (character & 0x3FU));
        character >>= 6U;
    }
    bytes[0] = (char)(unsigned char)(marks[size] | character);
    return size;
}

bool emp_json_copy_text(const emp_json_t *json, size_t start, char *buffer, size_t capacity)
{
    size_t used = 0;
    size_t at = start + 1U;
    while (at < json->length && json->text[at] != '"') {
        char bytes[4] = {json->text[at]};
        size_t size = 1;
        size_t read = 1;
        if (json->text[at] == '\\') {
            uint32_t character = 0;
            read = read_escape(json->text + at, json->length - at, &character);
            size = write_character(character, bytes);
        }
        if (read == 0U || size >= capacity - used) {
            return false;
        }
        (void)memcpy(buffer + used, bytes, size);
        used += size;
        at += read;
    }
    buffer[used] = '\0';
    return true;
}

/* --- Numbers --- */

/* A number is digits * 10^exponent. */
typedef struct decimal {
    uint64_t digits;
    int32_t exponent; /* The length of the file is its limit. */
} decimal_t;

static bool is_digit(char character)
{
    return character >= '0' && character <= '9';
}

static void read_digits(emp_json_t *json, decimal_t *decimal, bool is_fraction)
{
    static const uint64_t digits_max = 100000000000000000U; /* More digits do not change a float. */
    while (is_digit(peek(json))) {
        const bool is_kept = decimal->digits < digits_max;
        if (is_kept) {
            decimal->digits = decimal->digits * 10U + (uint64_t)(peek(json) - '0');
        }
        if (is_kept && is_fraction) {
            decimal->exponent--;
        } else if (!is_kept && !is_fraction) {
            decimal->exponent++;
        }
        json->at++;
    }
}

static bool read_exponent(emp_json_t *json, decimal_t *decimal)
{
    enum { EXPONENT_MAX = 1000000 }; /* larger than the number of digits in a file */
    json->at++;
    const bool is_negative = peek(json) == '-';
    if (is_negative || peek(json) == '+') {
        json->at++;
    }
    if (!is_digit(peek(json))) {
        return fail_here(json, "A digit is missing here.");
    }
    int32_t exponent = 0;
    while (is_digit(peek(json))) {
        exponent = exponent < EXPONENT_MAX ? exponent * 10 + (peek(json) - '0') : exponent;
        json->at++;
    }
    decimal->exponent += is_negative ? -exponent : exponent;
    return true;
}

/* strtod depends on the language of the system, and it needs a terminator. */
static double decimal_value(decimal_t decimal)
{
    enum { POWER_MAX = 400 }; /* A larger power of ten gives 0 or infinity. */
    if (decimal.digits == 0U) {
        return 0.0;
    }
    const bool is_small = decimal.exponent < 0;
    const int32_t steps = is_small ? -decimal.exponent : decimal.exponent;
    double power = 1.0;
    for (int32_t i = 0; i < steps && i < POWER_MAX; i++) {
        power *= 10.0;
    }
    return is_small ? (double)decimal.digits / power : (double)decimal.digits * power;
}

static bool read_number(emp_json_t *json)
{
    const bool is_negative = peek(json) == '-';
    if (is_negative) {
        json->at++;
    }
    if (!is_digit(peek(json))) {
        return fail_here(json, "A digit is missing here.");
    }
    decimal_t decimal = {0};
    if (peek(json) == '0') {
        json->at++;
        if (is_digit(peek(json))) {
            return fail_here(json, "A number cannot start with 0 and a second digit.");
        }
    }
    read_digits(json, &decimal, false);
    if (peek(json) == '.') {
        json->at++;
        if (!is_digit(peek(json))) {
            return fail_here(json, "A digit is missing here.");
        }
        read_digits(json, &decimal, true);
    }
    if ((peek(json) == 'e' || peek(json) == 'E') && !read_exponent(json, &decimal)) {
        return false;
    }
    json->kind = EMP_JSON_NUMBER;
    json->number = is_negative ? -decimal_value(decimal) : decimal_value(decimal);
    return true;
}

/* --- Items --- */

static bool is_in_array(const emp_json_t *json)
{
    return json->depth > 0U && (json->arrays >> (json->depth - 1U) & 1U) != 0U;
}

static bool open_level(emp_json_t *json)
{
    if (json->depth == EMP_JSON_DEPTH_MAX) {
        return emp_json_fail(json->failure, EMP_ERROR_LIMIT_REACHED, json->at,
                             "The file has more than 32 levels of objects and arrays.");
    }
    const bool is_array = peek(json) == '[';
    const uint32_t bit = 1U << json->depth;
    json->arrays = is_array ? json->arrays | bit : json->arrays & ~bit;
    json->depth++;
    json->at++;
    json->kind = is_array ? EMP_JSON_ARRAY : EMP_JSON_OBJECT;
    json->place = EMP_JSON_BEFORE_FIRST;
    return true;
}

static bool close_level(emp_json_t *json)
{
    const bool is_array = is_in_array(json);
    if (peek(json) != (is_array ? ']' : '}')) {
        return fail_here(json, is_array ? "A \",\" or a \"]\" is missing here."
                                        : "A \",\" or a \"}\" is missing here.");
    }
    json->start = json->at;
    json->at++;
    json->depth--;
    json->kind = is_array ? EMP_JSON_ARRAY_END : EMP_JSON_OBJECT_END;
    json->place = EMP_JSON_AFTER_VALUE;
    return true;
}

static bool read_end(emp_json_t *json)
{
    if (json->at < json->length) {
        return fail_here(json, "The file has more text after its end.");
    }
    json->start = json->at;
    json->kind = EMP_JSON_END;
    return true;
}

static bool read_word(emp_json_t *json)
{
    static const struct {
        const char *word;
        emp_json_kind_t kind;
        bool is_true;
    } words[] = {{"true", EMP_JSON_BOOL, true}, {"false", EMP_JSON_BOOL, false}, {"null", EMP_JSON_NULL, false}};
    for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++) {
        const size_t size = strlen(words[i].word);
        if (size <= json->length - json->at && memcmp(json->text + json->at, words[i].word, size) == 0) {
            json->at += size;
            json->kind = words[i].kind;
            json->is_true = words[i].is_true;
            return true;
        }
    }
    return fail_here(json, "A value is missing here.");
}

static bool read_value(emp_json_t *json)
{
    const char first = peek(json);
    if (first == '{' || first == '[') {
        return open_level(json);
    }
    json->place = EMP_JSON_AFTER_VALUE;
    if (first == '"') {
        json->kind = EMP_JSON_STRING;
        return read_text(json);
    }
    return first == '-' || is_digit(first) ? read_number(json) : read_word(json);
}

static bool read_key(emp_json_t *json)
{
    if (peek(json) != '"') {
        return fail_here(json, "A name in quotation marks is missing here.");
    }
    if (!read_text(json)) {
        return false;
    }
    skip_space(json);
    if (peek(json) != ':') {
        return fail_here(json, "A \":\" is missing here.");
    }
    json->at++;
    json->kind = EMP_JSON_KEY;
    json->place = EMP_JSON_BEFORE_VALUE;
    return true;
}

bool emp_json_next(emp_json_t *json)
{
    skip_space(json);
    bool needs_key = false;
    if (json->place == EMP_JSON_AFTER_VALUE) {
        if (json->depth == 0U) {
            return read_end(json);
        }
        if (peek(json) != ',') {
            return close_level(json);
        }
        json->at++;
        skip_space(json);
        needs_key = !is_in_array(json);
    } else if (json->place == EMP_JSON_BEFORE_FIRST) {
        if (peek(json) == (is_in_array(json) ? ']' : '}')) {
            return close_level(json);
        }
        needs_key = !is_in_array(json);
    }
    json->start = json->at;
    return needs_key ? read_key(json) : read_value(json);
}

bool emp_json_finish(emp_json_t *json)
{
    if (json->kind != EMP_JSON_OBJECT && json->kind != EMP_JSON_ARRAY) {
        return true;
    }
    const uint32_t depth = json->depth;
    bool is_good = true;
    while (is_good && json->depth >= depth) {
        is_good = emp_json_next(json);
    }
    return is_good;
}
