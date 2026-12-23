/* A heap divides one memory block into ranges. */

#include <emp_internal/gpu_heap.h>
#include <empennage/testkit.h>
#include <stdio.h>

static bool take(emp_gpu_heap_t *heap, uint64_t size, uint64_t alignment, emp_gpu_range_kind_t kind,
                 uint64_t expected_offset, emp_gpu_range_t *range)
{
    return emp_gpu_heap_take(heap, size, alignment, kind, range) == EMP_OK && range->offset == expected_offset &&
           range->size == size;
}

static void check_ranges(void)
{
    emp_gpu_heap_t *heap = NULL;
    emp_check(emp_gpu_heap_create(1024, 1, &heap) == EMP_OK, "the heap exists");

    emp_gpu_range_t first;
    emp_gpu_range_t second;
    emp_gpu_range_t third;
    emp_check(take(heap, 100, 1, EMP_GPU_RANGE_BUFFER, 0, &first), "the first range is at 0");
    emp_check(take(heap, 300, 256, EMP_GPU_RANGE_BUFFER, 256, &second),
              "the second range starts at a multiple of its alignment");
    emp_check(emp_gpu_heap_used(heap) == 400U, "the heap counts the reserved bytes");
    emp_check(emp_gpu_heap_take(heap, 1024, 1, EMP_GPU_RANGE_BUFFER, &third) == EMP_ERROR_LIMIT_REACHED,
              "a full heap returns an error");
    emp_check(take(heap, 156, 1, EMP_GPU_RANGE_BUFFER, 100, &third),
              "a range can fill the space before a different range");

    emp_gpu_range_t found;
    emp_check(emp_gpu_heap_range_at(heap, 1, &found) && found.offset == 100U && found.size == 156U,
              "the heap lists its ranges in the order of their offsets");
    emp_check(!emp_gpu_heap_range_at(heap, 3, &found), "the list ends after the last range");

    emp_check(emp_gpu_heap_release(heap, (emp_gpu_range_t){.offset = 1, .size = 100}) == EMP_ERROR_INVALID_ARGUMENT,
              "the heap does not release a range that it did not give");
    emp_check(emp_gpu_heap_release(heap, first) == EMP_OK && emp_gpu_heap_release(heap, second) == EMP_OK &&
                  emp_gpu_heap_release(heap, third) == EMP_OK,
              "the heap releases the ranges in each order");
    emp_check(emp_gpu_heap_release(heap, first) == EMP_ERROR_INVALID_ARGUMENT, "a second release is an error");
    emp_check(emp_gpu_heap_used(heap) == 0U, "the heap is empty");
    emp_check(take(heap, 1024, 1, EMP_GPU_RANGE_BUFFER, 0, &first), "the free ranges are one range again");
    emp_gpu_heap_destroy(heap);
}

static void check_wrong_arguments(void)
{
    emp_gpu_heap_t *heap = NULL;
    emp_check(emp_gpu_heap_create(1024, 3, &heap) == EMP_ERROR_INVALID_ARGUMENT && heap == NULL,
              "the granularity must be a power of 2");
    emp_check(emp_gpu_heap_create(1024, 1, &heap) == EMP_OK, "the heap exists");
    emp_gpu_range_t range;
    emp_check(emp_gpu_heap_take(heap, 0, 1, EMP_GPU_RANGE_BUFFER, &range) == EMP_ERROR_INVALID_ARGUMENT,
              "a range has a minimum of one byte");
    emp_check(emp_gpu_heap_take(heap, 1, 0, EMP_GPU_RANGE_BUFFER, &range) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_gpu_heap_take(heap, 1, 24, EMP_GPU_RANGE_BUFFER, &range) == EMP_ERROR_INVALID_ARGUMENT,
              "the alignment must be a power of 2");
    emp_check(take(heap, 1, 1, EMP_GPU_RANGE_BUFFER, 0, &range), "the heap has one range");
    emp_check(emp_gpu_heap_take(heap, UINT64_MAX, 1, EMP_GPU_RANGE_BUFFER, &range) == EMP_ERROR_LIMIT_REACHED &&
                  emp_gpu_heap_take(heap, 1, UINT64_C(1) << 63U, EMP_GPU_RANGE_BUFFER, &range) ==
                      EMP_ERROR_LIMIT_REACHED,
              "very large values are an error");
    emp_gpu_heap_destroy(heap);
}

/* Vulkan needs a distance between a buffer and an image. Most GPUs have a small value or 1. */
static void check_granularity(void)
{
    emp_gpu_heap_t *heap = NULL;
    emp_check(emp_gpu_heap_create(4096, 1024, &heap) == EMP_OK, "the heap exists");
    emp_gpu_range_t buffer;
    emp_gpu_range_t image;
    emp_gpu_range_t next_image;
    emp_gpu_range_t range;
    emp_check(take(heap, 100, 1, EMP_GPU_RANGE_BUFFER, 0, &buffer), "the buffer is at 0");
    emp_check(take(heap, 100, 1, EMP_GPU_RANGE_IMAGE, 1024, &image), "the image is on the next page");
    emp_check(take(heap, 100, 1, EMP_GPU_RANGE_IMAGE, 1124, &next_image), "two images can share a page");
    emp_check(take(heap, 924, 1, EMP_GPU_RANGE_BUFFER, 100, &range), "a buffer can fill the page of a buffer");
    emp_check(emp_gpu_heap_release(heap, range) == EMP_OK, "the heap releases the buffer");
    emp_check(take(heap, 925, 1, EMP_GPU_RANGE_BUFFER, 2048, &range),
              "a buffer does not end on the page of an image");
    emp_check(emp_gpu_heap_release(heap, buffer) == EMP_OK, "the heap releases the first buffer");
    emp_check(take(heap, 1024, 1, EMP_GPU_RANGE_IMAGE, 0, &buffer), "an image can use the empty page");
    emp_gpu_heap_destroy(heap);
}

static void check_range_limit(void)
{
    emp_gpu_heap_t *heap = NULL;
    emp_check(emp_gpu_heap_create(UINT64_C(1) << 40U, 1, &heap) == EMP_OK, "the heap exists");
    emp_gpu_range_t range = {0};
    emp_result_t result = EMP_OK;
    unsigned int count = 0;
    while (count < 100000U && result == EMP_OK) {
        result = emp_gpu_heap_take(heap, 1, 1, EMP_GPU_RANGE_BUFFER, &range);
        count += result == EMP_OK ? 1U : 0U;
    }
    emp_check(result == EMP_ERROR_LIMIT_REACHED && count == 1024U, "the number of ranges has a limit");
    emp_check(emp_gpu_heap_release(heap, (emp_gpu_range_t){.offset = 500, .size = 1}) == EMP_OK &&
                  take(heap, 1, 1, EMP_GPU_RANGE_BUFFER, 500, &range),
              "after a release, the heap gives a range again");
    emp_gpu_heap_destroy(heap);
}

/* --- Comparison with a model --- */

enum {
    MODEL_SIZE = 4096, /* bytes */
    MODEL_PAGE = 64,
    MODEL_RANGES = 128,
    MODEL_STEPS = 20000
};

/* The model has one value for each byte: 0 is free, 1 is a buffer and 2 is an image. */
typedef struct model {
    unsigned char bytes[MODEL_SIZE];
    emp_gpu_range_t ranges[MODEL_RANGES];
    size_t count;
    uint64_t used;
    uint32_t random;
} model_t;

/* A linear congruential generator. Each run has the same sequence. */
static uint32_t next_random(model_t *model, uint32_t limit)
{
    model->random = model->random * 1664525U + 1013904223U;
    return (model->random >> 8U) % limit;
}

static bool model_accepts(const model_t *model, uint32_t offset, uint32_t size, unsigned char value)
{
    for (uint32_t i = offset; i < offset + size; i++) {
        if (model->bytes[i] != 0U) {
            return false;
        }
    }
    const uint32_t first = offset / MODEL_PAGE * MODEL_PAGE;
    const uint32_t end = (offset + size + MODEL_PAGE - 1U) / MODEL_PAGE * MODEL_PAGE;
    for (uint32_t i = first; i < end; i++) {
        if (model->bytes[i] != 0U && model->bytes[i] != value) {
            return false;
        }
    }
    return true;
}

/* Returns the lowest offset that the rules permit, or MODEL_SIZE. */
static uint32_t model_find(const model_t *model, uint32_t size, uint32_t alignment, unsigned char value)
{
    for (uint32_t offset = 0; offset + size <= MODEL_SIZE; offset += alignment) {
        if (model_accepts(model, offset, size, value)) {
            return offset;
        }
    }
    return MODEL_SIZE;
}

static void model_fill(model_t *model, emp_gpu_range_t range, unsigned char value)
{
    for (uint64_t i = 0; i < range.size; i++) {
        model->bytes[range.offset + i] = value;
    }
}

static bool take_step(emp_gpu_heap_t *heap, model_t *model)
{
    /* Most ranges are small. Some are large, so that the heap also gets full. */
    const uint32_t size = 1U + next_random(model, next_random(model, 8) == 0U ? 1024U : 96U);
    const uint32_t alignment = 1U << next_random(model, 9);
    const emp_gpu_range_kind_t kind = next_random(model, 2) == 0U ? EMP_GPU_RANGE_BUFFER : EMP_GPU_RANGE_IMAGE;
    const unsigned char value = kind == EMP_GPU_RANGE_BUFFER ? 1U : 2U;
    const uint32_t expected = model_find(model, size, alignment, value);
    emp_gpu_range_t range;
    const emp_result_t result = emp_gpu_heap_take(heap, size, alignment, kind, &range);
    if (expected == MODEL_SIZE) {
        return result == EMP_ERROR_LIMIT_REACHED;
    }
    if (result != EMP_OK || range.offset != expected || range.size != size) {
        return false;
    }
    model_fill(model, range, value);
    model->ranges[model->count] = range;
    model->count++;
    model->used += size;
    return true;
}

static bool release_step(emp_gpu_heap_t *heap, model_t *model)
{
    const size_t index = next_random(model, (uint32_t)model->count);
    const emp_gpu_range_t range = model->ranges[index];
    model_fill(model, range, 0);
    model->count--;
    model->ranges[index] = model->ranges[model->count];
    model->used -= range.size;
    return emp_gpu_heap_release(heap, range) == EMP_OK;
}

/* A random sequence leaves many small free ranges. */
static void check_fragmentation(void)
{
    static model_t model = {.random = 23};
    emp_gpu_heap_t *heap = NULL;
    emp_check(emp_gpu_heap_create(MODEL_SIZE, MODEL_PAGE, &heap) == EMP_OK, "the heap exists");
    unsigned int full = 0;
    bool is_equal = true;
    for (unsigned int step = 0; step < MODEL_STEPS && is_equal; step++) {
        /* The heap becomes almost full, then almost empty, and so on. */
        const uint32_t releases = step / 500U % 2U == 0U ? 3U : 6U;
        const size_t count = model.count;
        const bool releases_now =
            count == MODEL_RANGES || (count > 0U && next_random(&model, 10) < releases);
        is_equal = releases_now ? release_step(heap, &model) : take_step(heap, &model);
        full += !releases_now && model.count == count ? 1U : 0U;
        is_equal = is_equal && emp_gpu_heap_used(heap) == model.used;
        if (!is_equal) {
            (void)fprintf(stderr, "The heap and the model are different after step %u.\n", step);
        }
    }
    emp_check(is_equal, "the heap is equal to the model after each step");
    emp_check(full > 100U, "the sequence also fills the heap");

    while (model.count > 0U) {
        emp_check(release_step(heap, &model), "the heap releases each range");
    }
    emp_gpu_range_t range;
    emp_check(take(heap, MODEL_SIZE, 1, EMP_GPU_RANGE_IMAGE, 0, &range), "the free ranges are one range again");
    emp_gpu_heap_destroy(heap);
}

int main(void)
{
    check_ranges();
    check_wrong_arguments();
    check_granularity();
    check_range_limit();
    check_fragmentation();
    return emp_check_exit_code();
}
