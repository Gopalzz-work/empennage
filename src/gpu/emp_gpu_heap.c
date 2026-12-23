#include <emp_internal/gpu_heap.h>

#include <stddef.h>

emp_result_t emp_gpu_heap_create(uint64_t size, emp_gpu_heap_t **heap)
{
    (void)size;
    *heap = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_gpu_heap_destroy(emp_gpu_heap_t *heap)
{
    (void)heap;
}

emp_result_t emp_gpu_heap_take(emp_gpu_heap_t *heap, uint64_t size, uint64_t alignment, emp_gpu_range_t *range)
{
    (void)heap;
    (void)size;
    (void)alignment;
    *range = (emp_gpu_range_t){0};
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_gpu_heap_release(emp_gpu_heap_t *heap, emp_gpu_range_t range)
{
    (void)heap;
    (void)range;
    return EMP_ERROR_NOT_SUPPORTED;
}

uint64_t emp_gpu_heap_used(const emp_gpu_heap_t *heap)
{
    (void)heap;
    return 0;
}
