/* A list of the reserved ranges in the order of their offsets. The bytes between them are free, thus free ranges side by
 * side are always one range. */

#include <emp_internal/gpu_heap.h>
#include <emp_internal/memory.h>

#include <string.h>

enum { RANGES_MAX = 1024 };

struct emp_gpu_heap {
    uint64_t size;
    uint64_t granularity;
    uint64_t used;
    size_t count;
    emp_gpu_range_t ranges[RANGES_MAX];
    emp_gpu_range_kind_t kinds[RANGES_MAX]; /* the kind of the range with the same index */
};

static bool is_power_of_2(uint64_t value)
{
    return value != 0U && (value & (value - 1U)) == 0U;
}

/* Increases offset to a multiple of alignment, but not above limit. */
static uint64_t align_up(uint64_t offset, uint64_t alignment, uint64_t limit)
{
    const uint64_t padding = (alignment - (offset & (alignment - 1U))) & (alignment - 1U);
    return padding < limit - offset ? offset + padding : limit;
}

emp_result_t emp_gpu_heap_create(uint64_t size, uint64_t granularity, emp_gpu_heap_t **heap)
{
    *heap = NULL;
    if (!is_power_of_2(granularity)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    emp_gpu_heap_t *made = emp_alloc_zeroed(1, sizeof(*made));
    if (made == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    made->size = size;
    made->granularity = granularity;
    *heap = made;
    return EMP_OK;
}

void emp_gpu_heap_destroy(emp_gpu_heap_t *heap)
{
    emp_free(heap);
}

/* Calculates the free bytes before the range with this index that an object of this kind can use. For the last index,
 * these are the bytes behind the last range. */
static emp_gpu_range_t free_range(const emp_gpu_heap_t *heap, size_t index, emp_gpu_range_kind_t kind)
{
    uint64_t start = 0;
    uint64_t end = heap->size;
    if (index < heap->count) {
        end = heap->ranges[index].offset;
        if (heap->kinds[index] != kind) {
            end &= ~(heap->granularity - 1U); /* The next range uses a part of this page. */
        }
    }
    if (index > 0U) {
        start = heap->ranges[index - 1U].offset + heap->ranges[index - 1U].size;
        if (heap->kinds[index - 1U] != kind) {
            start = align_up(start, heap->granularity, heap->size);
        }
    }
    return (emp_gpu_range_t){.offset = start, .size = end > start ? end - start : 0U};
}

static void insert(emp_gpu_heap_t *heap, size_t index, emp_gpu_range_t range, emp_gpu_range_kind_t kind)
{
    const size_t moved = heap->count - index;
    (void)memmove(&heap->ranges[index + 1U], &heap->ranges[index], moved * sizeof(heap->ranges[0]));
    (void)memmove(&heap->kinds[index + 1U], &heap->kinds[index], moved * sizeof(heap->kinds[0]));
    heap->ranges[index] = range;
    heap->kinds[index] = kind;
    heap->count++;
    heap->used += range.size;
}

emp_result_t emp_gpu_heap_take(emp_gpu_heap_t *heap, uint64_t size, uint64_t alignment, emp_gpu_range_kind_t kind,
                               emp_gpu_range_t *range)
{
    *range = (emp_gpu_range_t){0};
    if (size == 0U || !is_power_of_2(alignment)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (heap->count == RANGES_MAX) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    for (size_t i = 0; i <= heap->count; i++) {
        const emp_gpu_range_t space = free_range(heap, i, kind);
        const uint64_t end = space.offset + space.size;
        const uint64_t offset = align_up(space.offset, alignment, end);
        if (size <= end - offset) {
            *range = (emp_gpu_range_t){.offset = offset, .size = size};
            insert(heap, i, *range, kind);
            return EMP_OK;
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
            const size_t moved = heap->count - i;
            (void)memmove(&heap->ranges[i], &heap->ranges[i + 1U], moved * sizeof(heap->ranges[0]));
            (void)memmove(&heap->kinds[i], &heap->kinds[i + 1U], moved * sizeof(heap->kinds[0]));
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
