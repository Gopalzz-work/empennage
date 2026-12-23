/* Files for the devtools. Only a build with EMP_BUILD_DEVTOOLS has these functions, thus the app of a customer does not
 * contain them. They use SDL3, and only the platform module calls SDL3. A path is UTF-8. */

#ifndef EMP_INTERNAL_FILE_H
#define EMP_INTERNAL_FILE_H

#include <empennage/core.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Two states of a path are equal if nobody changed the file between them. The times are only for this comparison. */
typedef struct emp_file_state {
    bool exists; /* false also for a folder. All other values are then 0. */
    uint64_t size;
    int64_t modify_time;
    int64_t create_time;
} emp_file_state_t;

/* Does not open the file. */
emp_file_state_t emp_file_state(const char *path);

/* Reads a full file. length receives its size.
 * Returns EMP_ERROR_LIMIT_REACHED if the file is larger than capacity, and EMP_ERROR_FILE if the system cannot read it,
 * for example because a different program writes it. After an error, length is 0. */
emp_result_t emp_file_read(const char *path, char *buffer, size_t capacity, size_t *length);

#endif
