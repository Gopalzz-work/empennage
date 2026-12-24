/* LVGL allocates through mimalloc, and the malloc of the app does not change. */

#include <emp_internal/memory.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <mimalloc.h>
#include <stdlib.h>

static void check_lvgl_memory(void)
{
    unsigned char *block = lv_malloc(64);
    emp_check(block != NULL && mi_any_heap_contains(block), "lv_malloc uses mimalloc");
    if (block == NULL) {
        return;
    }
    block[63] = 42;

    unsigned char *larger = lv_realloc(block, 100000);
    emp_check(larger != NULL && mi_any_heap_contains(larger), "lv_realloc uses mimalloc");
    emp_check(larger != NULL && larger[63] == 42, "lv_realloc keeps the content");
    lv_free(larger != NULL ? larger : block);
}

static void check_app_memory(void)
{
    unsigned char *block = malloc(64);
    emp_check(block != NULL, "malloc of the app returns a block");
    if (block == NULL) {
        return;
    }
    block[63] = 42;
    emp_check(!mi_any_heap_contains(block), "malloc of the app does not use mimalloc");
    free(block);
}

static void check_allocation_count(void)
{
    const uint64_t before = emp_allocation_count();
    void *block = lv_malloc(64);
    emp_check(emp_allocation_count() == before + 1U, "the count includes a block of LVGL");
    lv_free(block);
    emp_check(emp_allocation_count() == before + 1U, "the release of a block is not an allocation");
}

static void check_own_allocation_count(void)
{
    const uint64_t all = emp_allocation_count();
    const uint64_t own = emp_own_allocation_count();
    lv_free(lv_realloc(lv_malloc(64), 128));
    emp_check(emp_own_allocation_count() == own, "the count of Empennage does not include LVGL");

    emp_free(emp_realloc(emp_alloc(64), 128));
    emp_free(emp_alloc_zeroed(2, 64));
    emp_check(emp_own_allocation_count() == own + 3U, "the count of Empennage includes its new blocks and size changes");
    emp_check(emp_allocation_count() == all + 5U, "the count of all allocations includes both");
}

static bool is_large(size_t size)
{
    return size > 1000U;
}

static void check_simulated_failure(void)
{
    void *block = emp_alloc(64);
    emp_memory_simulate_failure(is_large);
    emp_check(emp_alloc(1001) == NULL && emp_alloc_zeroed(2, 1000) == NULL && emp_realloc(block, 2000) == NULL &&
                  lv_malloc(1001) == NULL && lv_realloc(block, 2000) == NULL,
              "a test can make allocations fail");
    void *small = emp_alloc(1000);
    emp_check(small != NULL, "the other allocations work");
    emp_memory_simulate_failure(NULL);
    void *large = emp_alloc(1001);
    emp_check(large != NULL, "the simulation ends");
    emp_free(large);
    emp_free(small);
    emp_free(block);
}

int main(void)
{
    emp_check(emp_start(NULL) == EMP_OK, "the start succeeds");
    check_lvgl_memory();
    check_app_memory();
    check_allocation_count();
    check_own_allocation_count();
    check_simulated_failure();
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
    return emp_check_exit_code();
}
