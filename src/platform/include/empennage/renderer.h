/* Information about the active renderer. */

#ifndef EMPENNAGE_RENDERER_H
#define EMPENNAGE_RENDERER_H

#include <empennage/core.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emp_renderer_info {
    emp_renderer_t renderer;    /* EMP_RENDERER_VULKAN, always with a GPU, or EMP_RENDERER_SOFTWARE */
    char device[256];           /* The name of the GPU, or an empty text */
    char driver[256];           /* The name and the version of the GPU driver, or an empty text */
    bool dual_source_blending;  /* The GPU can draw subpixel text. */
} emp_renderer_info_t;

/* Writes the information to info. An app can use it to show that the slower software renderer is active. With
 * EMP_RENDERER_AUTO, the renderer can change in the first emp_window_open. Thus ask after this call.
 * Returns EMP_ERROR_NOT_STARTED before the end of emp_start. */
emp_result_t emp_renderer_info(emp_renderer_info_t *info);

#ifdef __cplusplus
}
#endif

#endif
