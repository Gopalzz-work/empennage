/* The custom allocator of LVGL. LVGL calls these functions because lv_conf.h selects LV_STDLIB_CUSTOM. */

#include "memory_private.h"

#include <emp_internal/memory.h>

#include <lvgl.h>

/* LV_VERSION_CHECK rejects a later major version, thus it is not used here. */
#if LVGL_VERSION_MAJOR * 10000 + LVGL_VERSION_MINOR * 100 + LVGL_VERSION_PATCH < 90601
#error "Empennage needs LVGL 9.6.1 or later."
#endif

#if LV_USE_STDLIB_MALLOC != LV_STDLIB_CUSTOM
#error "Set LV_USE_STDLIB_MALLOC to LV_STDLIB_CUSTOM in lv_conf.h. See docs/build.md."
#endif

/* SDL2 and SDL3 have functions with equal names and different arguments. The linker gives no warning. */
#if LV_USE_SDL
#error "Set LV_USE_SDL to 0 in lv_conf.h. It needs SDL2, but Empennage uses SDL3. See docs/build.md."
#endif

/* LVGL 10 does not have this setting. */
#if defined(LV_USE_DRAW_SDL) && LV_USE_DRAW_SDL
#error "Set LV_USE_DRAW_SDL to 0 in lv_conf.h. It needs SDL2, but Empennage uses SDL3. See docs/build.md."
#endif

void lv_mem_init(void)
{
}

void lv_mem_deinit(void)
{
}

lv_mem_pool_t lv_mem_add_pool(void *mem, size_t bytes)
{
    /* mimalloc has no pools that LVGL can add. */
    (void)mem;
    (void)bytes;
    return NULL;
}

void lv_mem_remove_pool(lv_mem_pool_t pool)
{
    (void)pool;
}

void *lv_malloc_core(size_t size)
{
    return emp_alloc_for_lvgl(size);
}

void *lv_realloc_core(void *p, size_t new_size)
{
    return emp_realloc_for_lvgl(p, new_size);
}

void lv_free_core(void *p)
{
    emp_free(p);
}

void lv_mem_monitor_core(lv_mem_monitor_t *mon_p)
{
    /* lv_mem_monitor sets all values to 0 first. mimalloc has no fixed heap size to report. */
    (void)mon_p;
}

lv_result_t lv_mem_test_core(void)
{
    void *block = emp_alloc(1);
    if (block == NULL) {
        return LV_RESULT_INVALID;
    }
    emp_free(block);
    return LV_RESULT_OK;
}
