/* Memory for LVGL. Only emp_lvgl_memory.c calls these functions. */

#ifndef EMP_MEMORY_PRIVATE_H
#define EMP_MEMORY_PRIVATE_H

#include <stddef.h>

/* As emp_alloc and emp_realloc, but emp_own_allocation_count does not include the call. */
void *emp_alloc_for_lvgl(size_t size);
void *emp_realloc_for_lvgl(void *block, size_t size);

#endif
