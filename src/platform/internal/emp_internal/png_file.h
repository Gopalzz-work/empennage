/* PNG files for the golden images of the testkit. Only a build with EMP_BUILD_TESTS has these functions, thus an app does
 * not contain them. They use SDL3, and only the platform module calls SDL3. They work before emp_start. */

#ifndef EMP_INTERNAL_PNG_FILE_H
#define EMP_INTERNAL_PNG_FILE_H

#include <empennage/core.h>
#include <stdint.h>

/* Reads an image. A pixel has the 4 bytes red, green, blue and alpha. The rows have no padding. The caller releases the
 * pixels with emp_free. Returns EMP_ERROR_FILE if the file does not exist, and EMP_ERROR_BAD_FORMAT if it is not a
 * correct PNG file. */
emp_result_t emp_png_read(const char *path, uint8_t **pixels, int32_t *width, int32_t *height);

/* Writes an image with the same pixel format. Makes the folders of the path if they do not exist. */
emp_result_t emp_png_write(const char *path, const uint8_t *pixels, int32_t width, int32_t height);

#endif
