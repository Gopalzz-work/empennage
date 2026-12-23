/* A heap divides one memory block into ranges. */

#include <emp_internal/gpu_heap.h>
#include <empennage/testkit.h>
#include <stddef.h>

int main(void)
{
    emp_gpu_heap_t *heap = NULL;
    emp_check(emp_gpu_heap_create(1024, &heap) == EMP_OK, "the heap exists");

    emp_gpu_range_t first;
    emp_gpu_range_t second;
    emp_gpu_range_t third;
    emp_check(emp_gpu_heap_take(heap, 100, 1, &first) == EMP_OK && first.offset == 0U, "the first range is at 0");
    emp_check(emp_gpu_heap_take(heap, 300, 256, &second) == EMP_OK && second.offset == 256U,
              "the second range starts at a multiple of its alignment");
    emp_check(emp_gpu_heap_used(heap) == 400U, "the heap counts the reserved bytes");
    emp_check(emp_gpu_heap_take(heap, 1024, 1, &third) == EMP_ERROR_LIMIT_REACHED, "a full heap returns an error");
    emp_check(emp_gpu_heap_take(heap, 156, 1, &third) == EMP_OK && third.offset == 100U,
              "a range can fill the space before a different range");

    emp_check(emp_gpu_heap_release(heap, (emp_gpu_range_t){.offset = 1, .size = 100}) == EMP_ERROR_INVALID_ARGUMENT,
              "the heap does not release a range that it did not give");
    emp_check(emp_gpu_heap_release(heap, first) == EMP_OK && emp_gpu_heap_release(heap, second) == EMP_OK &&
                  emp_gpu_heap_release(heap, third) == EMP_OK,
              "the heap releases the ranges in each order");
    emp_check(emp_gpu_heap_used(heap) == 0U, "the heap is empty");
    emp_check(emp_gpu_heap_take(heap, 1024, 1, &first) == EMP_OK, "the free ranges are one range again");

    emp_gpu_heap_destroy(heap);
    return emp_check_exit_code();
}
