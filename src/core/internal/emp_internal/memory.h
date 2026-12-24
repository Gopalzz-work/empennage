/* Memory for all modules. It comes from mimalloc, not from the malloc of the app. */

#ifndef EMP_INTERNAL_MEMORY_H
#define EMP_INTERNAL_MEMORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Returns NULL if there is no memory. The caller releases the block with emp_free. */
void *emp_alloc(size_t size);

/* As emp_alloc, for an array. All bytes are 0. Returns NULL if count * size is too large. */
void *emp_alloc_zeroed(size_t count, size_t size);

/* Changes the size of a block. After a failure it returns NULL, and the old block stays valid. */
void *emp_realloc(void *block, size_t size);

/* The block can be NULL. */
void emp_free(void *block);

/* Returns the number of allocations of the calling thread: new blocks and size changes. LVGL blocks are included.
 * A test compares two values to find allocations in a steady frame. */
uint64_t emp_allocation_count(void);

/* As emp_allocation_count, but without the blocks that LVGL allocates. A block that LVGL allocates because Empennage
 * calls an lv_ function is a block of LVGL. */
uint64_t emp_own_allocation_count(void);

/* For tests: each allocation of the calling thread asks failure, also those of LVGL. If it returns true, the allocation
 * returns NULL. NULL ends the simulation. */
void emp_memory_simulate_failure(bool (*failure)(size_t size));

#endif
