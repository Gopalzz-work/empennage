/* The memory that an app uses now. */

#ifndef USED_MEMORY_H
#define USED_MEMORY_H

#include <stddef.h>

/* Returns the number of bytes that LVGL and Empennage use now. The memory of the GPU driver and of SDL3 is not in it. */
size_t used_memory(void);

#endif
