#include <emp_internal/memory.h>

#include <mimalloc.h>

void *emp_alloc(size_t size)
{
    return mi_malloc(size);
}

void *emp_alloc_zeroed(size_t count, size_t size)
{
    return mi_calloc(count, size);
}

void *emp_realloc(void *block, size_t size)
{
    return mi_realloc(block, size);
}

void emp_free(void *block)
{
    mi_free(block);
}
