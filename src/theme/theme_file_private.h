/* The parts of the theme file reader. emp_theme_parse does these steps:
 *
 * 1. emp_theme_file_index reads the full text one time and makes a list of all groups and tokens. It then finds the
 *    token of each reference, and finds circular references.
 * 2. emp_theme_file_values reads the value of each token that the theme uses.
 *
 * A step returns false after an error, and file->failure then contains the place and the reason. All data is on the
 * stack of the caller. */

#ifndef EMP_THEME_FILE_PRIVATE_H
#define EMP_THEME_FILE_PRIVATE_H

#include <emp_internal/json.h>

#include <empennage/tokens.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* docs/theme-files.md names these limits. */
enum {
    EMP_THEME_FILE_NODES_MAX = 1024,
    EMP_THEME_FILE_NAME_MAX = 64,       /* bytes, with the terminator */
    EMP_THEME_FILE_REFERENCE_MAX = 256, /* bytes, with the terminator */
    EMP_THEME_FILE_CHAIN_MAX = 32
};

/* The types of the format. The types after shadow have no use in a theme. */
typedef enum emp_theme_file_type {
    EMP_THEME_FILE_NO_TYPE,
    EMP_THEME_FILE_COLOR,
    EMP_THEME_FILE_DIMENSION,
    EMP_THEME_FILE_FONT,
    EMP_THEME_FILE_SHADOW,
    EMP_THEME_FILE_OTHER_TYPES
} emp_theme_file_type_t;

/* A group or a token. A position is the number of a byte in the text. */
typedef struct emp_theme_file_node {
    uint32_t name_at;
    uint32_t value_at;  /* 0: This is a group. */
    uint32_t name_hash; /* makes the search for a name fast */
    uint16_t parent;
    uint16_t target; /* The value is a reference to this token. 0: The value is not a reference. */
    uint8_t type;    /* the $type of the node itself */
    bool has_children;
} emp_theme_file_node_t;

typedef struct emp_theme_file {
    const char *text;
    size_t length;
    emp_json_failure_t failure;
    size_t count;
    emp_theme_file_node_t nodes[EMP_THEME_FILE_NODES_MAX + 1]; /* The first node is the file itself. */
} emp_theme_file_t;

/* Sets an error of the format. It always returns false. */
bool emp_theme_file_fail(emp_theme_file_t *file, size_t at, const char *message);

bool emp_theme_file_index(emp_theme_file_t *file);

/* Returns true if the string at this position is a reference, such as "{palette.blue}". */
bool emp_theme_file_is_reference(const emp_theme_file_t *file, size_t at);

/* Finds the token that the reference at this position names. */
bool emp_theme_file_find(emp_theme_file_t *file, size_t at, size_t *node);

/* Follows the references of a token. Returns the token that has a value. */
size_t emp_theme_file_follow(const emp_theme_file_t *file, size_t node);

/* Returns the type of a token that has a value: its own type, or the type of the nearest group. */
uint8_t emp_theme_file_type_of(const emp_theme_file_t *file, size_t node);

bool emp_theme_file_values(emp_theme_file_t *file, emp_tokens_t *tokens);

/* The color spaces that the reader supports, with the components of the Design Tokens format. */
typedef enum emp_color_space {
    EMP_COLOR_SPACE_SRGB,
    EMP_COLOR_SPACE_SRGB_LINEAR,
    EMP_COLOR_SPACE_HSL,
    EMP_COLOR_SPACE_OKLAB,
    EMP_COLOR_SPACE_OKLCH
} emp_color_space_t;

/* Returns the nearest sRGB color as 0xRRGGBB: a channel outside sRGB is cut to 0 or 255, as in the palette. */
uint32_t emp_color_space_rgb(emp_color_space_t space, const double components[3]);

#endif
