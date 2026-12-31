/* Fonts that an app adds. Empennage contains the family "Inter", if the CMake option EMP_FONT is not none. */

#ifndef EMPENNAGE_FONT_H
#define EMPENNAGE_FONT_H

#include <empennage/core.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emp_font_desc {
    /* The name that a theme uses, shorter than EMP_FONT_FAMILY_MAX. Several files can have the same name, for example
     * one file for each weight. The file itself supplies its weights. */
    const char *family;
    const char *path; /* A TrueType or OpenType file. The path is UTF-8. NULL: use data and size. */
    const void *data; /* The content of such a file. It must stay valid until emp_stop. */
    size_t size;
    bool fallback; /* The font also supplies characters that a different family does not have. */
} emp_font_desc_t;

/* Adds a font until emp_stop. Call it after emp_start and before a theme uses the family.
 * Returns EMP_ERROR_FILE, EMP_ERROR_BAD_FORMAT for a damaged file, or EMP_ERROR_LIMIT_REACHED if the app has
 * EMP_FONT_FILES_MAX fonts. After an error, the font is not added. */
emp_result_t emp_font_add(const emp_font_desc_t *desc);

#ifdef __cplusplus
}
#endif

#endif
