/* Finds the files that emp_check_image saves after a failure. */

#ifndef IMAGE_FILES_H
#define IMAGE_FILES_H

#include <stdbool.h>

/* kind is "actual", "expected" or "difference". */
bool has_image_file(const char *name, const char *kind);

#endif
