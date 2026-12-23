/* Divides one large memory block into ranges. It does not call Vulkan, thus a test can use it without a GPU. */

#ifndef EMP_INTERNAL_GPU_HEAP_H
#define EMP_INTERNAL_GPU_HEAP_H

#include <empennage/core.h>
#include <stdint.h>

typedef struct emp_gpu_heap emp_gpu_heap_t;

typedef struct emp_gpu_range {
    uint64_t offset;
    uint64_t size;
} emp_gpu_range_t;

/* Makes a heap for size bytes. The heap has a fixed maximum number of ranges. */
emp_result_t emp_gpu_heap_create(uint64_t size, emp_gpu_heap_t **heap);

/* heap can be NULL. */
void emp_gpu_heap_destroy(emp_gpu_heap_t *heap);

/* Reserves a range. alignment must be a power of 2. Returns EMP_ERROR_LIMIT_REACHED if there is no free range of this
 * size, or if the heap has its maximum number of ranges. It allocates no memory. */
emp_result_t emp_gpu_heap_take(emp_gpu_heap_t *heap, uint64_t size, uint64_t alignment, emp_gpu_range_t *range);

/* Releases a range. The heap joins free ranges that are side by side. Returns EMP_ERROR_INVALID_ARGUMENT if
 * emp_gpu_heap_take did not reserve the range. */
emp_result_t emp_gpu_heap_release(emp_gpu_heap_t *heap, emp_gpu_range_t range);

/* Returns the number of reserved bytes. A test uses it to find a range that was not released. */
uint64_t emp_gpu_heap_used(const emp_gpu_heap_t *heap);

#endif
