/* Divides one large memory block into ranges. It does not call Vulkan, thus a test can use it without a GPU. */

#ifndef EMP_INTERNAL_GPU_HEAP_H
#define EMP_INTERNAL_GPU_HEAP_H

#include <empennage/core.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct emp_gpu_heap emp_gpu_heap_t;

/* What a range contains. Vulkan needs a distance between the two kinds: see bufferImageGranularity. */
typedef enum emp_gpu_range_kind {
    EMP_GPU_RANGE_BUFFER,
    EMP_GPU_RANGE_IMAGE
} emp_gpu_range_kind_t;

typedef struct emp_gpu_range {
    uint64_t offset;
    uint64_t size;
} emp_gpu_range_t;

/* Makes a heap for size bytes. The heap has a fixed maximum number of ranges. The heap divides its bytes into pages of
 * granularity bytes, and no page contains parts of a buffer and of an image. granularity must be a power of 2. */
emp_result_t emp_gpu_heap_create(uint64_t size, uint64_t granularity, emp_gpu_heap_t **heap);

/* heap can be NULL. */
void emp_gpu_heap_destroy(emp_gpu_heap_t *heap);

/* Reserves the first free range with this size. alignment must be a power of 2. Returns EMP_ERROR_LIMIT_REACHED if there
 * is no such range, or if the heap has its maximum number of ranges. It allocates no memory. */
emp_result_t emp_gpu_heap_take(emp_gpu_heap_t *heap, uint64_t size, uint64_t alignment, emp_gpu_range_kind_t kind,
                               emp_gpu_range_t *range);

/* Releases a range. The heap joins free ranges that are side by side. Returns EMP_ERROR_INVALID_ARGUMENT if
 * emp_gpu_heap_take did not reserve the range. */
emp_result_t emp_gpu_heap_release(emp_gpu_heap_t *heap, emp_gpu_range_t range);

/* Returns the number of reserved bytes. */
uint64_t emp_gpu_heap_used(const emp_gpu_heap_t *heap);

/* Writes the reserved range with this index, in the order of the offsets. Returns false if there are fewer ranges. The
 * stop of the renderer uses it to report the ranges that were not released. */
bool emp_gpu_heap_range_at(const emp_gpu_heap_t *heap, size_t index, emp_gpu_range_t *range);

#endif
