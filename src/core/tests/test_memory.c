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

int main(void)
{
    emp_check(emp_start(NULL) == EMP_OK, "the start succeeds");
    check_lvgl_memory();
    check_app_memory();
    check_allocation_count();
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
    return emp_check_exit_code();
}
