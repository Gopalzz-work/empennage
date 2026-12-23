/* A list of the reserved ranges in the order of their offsets. The bytes between them are free, thus free ranges side by
 * side are always one range. */

#include <emp_internal/gpu_heap.h>
#include <emp_internal/memory.h>

#include <stddef.h>
#include <string.h>

enum { RANGES_MAX = 1024 };

struct emp_gpu_heap {
    uint64_t size;
    uint64_t used;
    size_t count;
    emp_gpu_range_t ranges[RANGES_MAX];
};

emp_result_t emp_gpu_heap_create(uint64_t size, uint64_t granularity, emp_gpu_heap_t **heap)
{
    (void)granularity;
    *heap = emp_alloc_zeroed(1, sizeof(**heap));
    if (*heap == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (*heap)->size = size;
    return EMP_OK;
}

void emp_gpu_heap_destroy(emp_gpu_heap_t *heap)
{
    emp_free(heap);
}

emp_result_t emp_gpu_heap_take(emp_gpu_heap_t *heap, uint64_t size, uint64_t alignment, emp_gpu_range_kind_t kind,
                               emp_gpu_range_t *range)
{
    (void)kind;
    *range = (emp_gpu_range_t){0};
    if (size == 0U || alignment == 0U || (alignment & (alignment - 1U)) != 0U) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (heap->count == RANGES_MAX) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    uint64_t free_start = 0;
    /* Takes the first free range that is large enough. The last one is behind the last reserved range. */
    for (size_t i = 0; i <= heap->count; i++) {
        const uint64_t free_end = i < heap->count ? heap->ranges[i].offset : heap->size;
        const uint64_t padding = (alignment - (free_start & (alignment - 1U))) & (alignment - 1U);
        const uint64_t free_size = free_end - free_start;
        if (padding < free_size && size <= free_size - padding) {
            *range = (emp_gpu_range_t){.offset = free_start + padding, .size = size};
            (void)memmove(&heap->ranges[i + 1U], &heap->ranges[i], (heap->count - i) * sizeof(heap->ranges[0]));
            heap->ranges[i] = *range;
            heap->count++;
            heap->used += size;
            return EMP_OK;
        }
        if (i < heap->count) {
            free_start = heap->ranges[i].offset + heap->ranges[i].size;
        }
    }
    return EMP_ERROR_LIMIT_REACHED;
}

emp_result_t emp_gpu_heap_release(emp_gpu_heap_t *heap, emp_gpu_range_t range)
{
    for (size_t i = 0; i < heap->count; i++) {
        if (heap->ranges[i].offset == range.offset && heap->ranges[i].size == range.size) {
            heap->count--;
            heap->used -= range.size;
            (void)memmove(&heap->ranges[i], &heap->ranges[i + 1U], (heap->count - i) * sizeof(heap->ranges[0]));
            return EMP_OK;
        }
    }
    return EMP_ERROR_INVALID_ARGUMENT;
}

uint64_t emp_gpu_heap_used(const emp_gpu_heap_t *heap)
{
    return heap->used;
}

bool emp_gpu_heap_range_at(const emp_gpu_heap_t *heap, size_t index, emp_gpu_range_t *range)
{
    *range = index < heap->count ? heap->ranges[index] : (emp_gpu_range_t){0};
    return index < heap->count;
}
