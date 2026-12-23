#include <emp_internal/memory.h>

#include <mimalloc.h>

/* Each thread counts its own blocks, thus the counter needs no lock. */
static _Thread_local uint64_t allocation_count;

void *emp_alloc(size_t size)
{
    allocation_count++;
    return mi_malloc(size);
}

void *emp_alloc_zeroed(size_t count, size_t size)
{
    allocation_count++;
    return mi_calloc(count, size);
}

void *emp_realloc(void *block, size_t size)
{
    allocation_count++;
    return mi_realloc(block, size);
}

void emp_free(void *block)
{
    mi_free(block);
}

uint64_t emp_allocation_count(void)
{
    return allocation_count;
}
