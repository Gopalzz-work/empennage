#include "memory_private.h"

#include <emp_internal/memory.h>

#include <mimalloc.h>

/* Each thread counts its own blocks, thus the counters need no lock. */
static _Thread_local uint64_t own_count;
static _Thread_local uint64_t lvgl_count;

static _Thread_local bool (*simulated_failure)(size_t size); /* NULL: normal operation */

static bool fails(size_t size)
{
    return simulated_failure != NULL && simulated_failure(size);
}

void emp_memory_simulate_failure(bool (*failure)(size_t size))
{
    simulated_failure = failure;
}

void *emp_alloc(size_t size)
{
    own_count++;
    return fails(size) ? NULL : mi_malloc(size);
}

void *emp_alloc_zeroed(size_t count, size_t size)
{
    own_count++;
    return fails(count * size) ? NULL : mi_calloc(count, size); /* mi_calloc checks the product. */
}

void *emp_realloc(void *block, size_t size)
{
    own_count++;
    return fails(size) ? NULL : mi_realloc(block, size);
}

void emp_free(void *block)
{
    mi_free(block);
}

void *emp_alloc_for_lvgl(size_t size)
{
    lvgl_count++;
    return fails(size) ? NULL : mi_malloc(size);
}

void *emp_realloc_for_lvgl(void *block, size_t size)
{
    lvgl_count++;
    return fails(size) ? NULL : mi_realloc(block, size);
}

uint64_t emp_allocation_count(void)
{
    return own_count + lvgl_count;
}

uint64_t emp_own_allocation_count(void)
{
    return own_count;
}
