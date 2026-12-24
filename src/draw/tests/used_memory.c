#include "used_memory.h"

#include <empennage/testkit.h>
#include <mimalloc.h>

static bool mi_cdecl add_area(const mi_heap_t *heap, const mi_heap_area_t *area, void *block, size_t size, void *user_data)
{
    (void)heap;
    (void)block;
    (void)size;
    size_t *used = user_data;
    *used += area->used * area->block_size;
    return true;
}

size_t used_memory(void)
{
    size_t used = 0;
    emp_check(mi_heap_visit_blocks(mi_heap_main(), false, add_area, &used) && used > 0U, "mimalloc counts the memory");
    return used;
}
