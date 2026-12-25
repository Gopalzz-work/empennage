/* Reads JSON (RFC 8259) from an untrusted text, one item after the other. The reader allocates no memory, writes no
 * static data and uses no recursion. Each item reads a minimum of one byte, thus each loop over the items ends. */

#ifndef EMP_INTERNAL_JSON_H
#define EMP_INTERNAL_JSON_H

#include <empennage/core.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { EMP_JSON_DEPTH_MAX = 32 };

/* The first error. All readers of one text share it. */
typedef struct emp_json_failure {
    emp_result_t result;
    size_t at; /* the byte in the text */
    char message[128];
} emp_json_failure_t;

typedef enum emp_json_kind {
    EMP_JSON_END, /* the end of the text */
    EMP_JSON_OBJECT,
    EMP_JSON_OBJECT_END,
    EMP_JSON_ARRAY,
    EMP_JSON_ARRAY_END,
    EMP_JSON_KEY,
    EMP_JSON_STRING,
    EMP_JSON_NUMBER,
    EMP_JSON_BOOL,
    EMP_JSON_NULL
} emp_json_kind_t;

typedef enum emp_json_place {
    EMP_JSON_BEFORE_VALUE,
    EMP_JSON_BEFORE_FIRST, /* after "{" or "[" */
    EMP_JSON_AFTER_VALUE
} emp_json_place_t;

typedef struct emp_json {
    const char *text;
    size_t length;
    emp_json_failure_t *failure;

    /* The last item */
    emp_json_kind_t kind;
    size_t start;
    double number;
    bool is_true;

    /* The position of the reader */
    size_t at;
    emp_json_place_t place;
    uint32_t depth;
    uint32_t arrays; /* One bit for each level: the level is an array, not an object. */
} emp_json_t;

/* Returns a reader for the value that starts at this byte. */
emp_json_t emp_json_open(const char *text, size_t length, size_t at, emp_json_failure_t *failure);

/* Reads the next item. Returns false after an error. */
bool emp_json_next(emp_json_t *json);

/* If the last item starts an object or an array, reads all items to its end. Returns false after an error. */
bool emp_json_finish(emp_json_t *json);

/* Writes the text of a key or a string that emp_json_next accepted. start is the byte of its first quotation mark.
 * Returns false if the text with its terminator needs more bytes than capacity. */
bool emp_json_copy_text(const emp_json_t *json, size_t start, char *buffer, size_t capacity);

/* Sets the error. It always returns false. */
bool emp_json_fail(emp_json_failure_t *failure, emp_result_t result, size_t at, const char *message);

#endif
