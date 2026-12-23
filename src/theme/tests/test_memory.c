/* A theme change can allocate memory, but many changes must not increase the memory in use. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <mimalloc.h>
#include <stddef.h>

enum { WIDGET_COUNT = 40, CHANGE_COUNT = 200 };

static bool add_area(const mi_heap_t *heap, const mi_heap_area_t *area, void *block, size_t block_size, void *total)
{
    (void)heap;
    (void)block;
    (void)block_size;
    *(size_t *)total += area->used * area->block_size;
    return true;
}

/* Returns the bytes in the blocks that LVGL and Empennage did not release. */
static size_t bytes_in_use(void)
{
    size_t total = 0;
    mi_collect(true);
    emp_check(mi_theap_visit_blocks(mi_theap_get_default(), false, add_area, &total), "the test can see all blocks");
    return total;
}

static void change_themes(int count)
{
    static const emp_theme_t *const themes[] = {&emp_theme_dark, &emp_theme_light};
    bool all_accepted = true;
    for (int i = 0; i < count; i++) {
        all_accepted = all_accepted && emp_theme_set(themes[i % 2]) == EMP_OK && emp_test_run(20) == EMP_OK;
    }
    emp_check(all_accepted, "the app accepts each theme");
}

int main(void)
{
    static const emp_style_t styles[] = {
        {.pad = 4, .bg = EMP_CARD, .border = 1, .border_color = EMP_BORDER, .radius = EMP_RADIUS_LG,
         .shadow = EMP_SHADOW_MD, .text_size = EMP_TEXT_SM, .text_color = EMP_CARD_FOREGROUND},
        {.bg = EMP_PRIMARY, .outline = 2, .outline_color = EMP_RING, .hover = {.bg = EMP_ACCENT}},
    };
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    for (int32_t i = 0; i < WIDGET_COUNT; i++) {
        lv_obj_t *widget = lv_obj_create(emp_test_screen());
        lv_obj_set_pos(widget, i % 8 * 40, i / 8 * 40);
        emp_check(emp_style_apply(widget, &styles[i % 2]) == EMP_OK, "the widget accepts the style");
    }
    change_themes(10);

    const size_t before = bytes_in_use();
    void *block = lv_malloc(1000);
    emp_check(bytes_in_use() >= before + 1000U, "the test sees a block that stays in use");
    lv_free(block);
    emp_check(bytes_in_use() == before, "the test sees that the app released the block");

    const uint64_t own = emp_test_own_allocation_count();
    change_themes(CHANGE_COUNT);
    emp_check(bytes_in_use() == before, "many theme changes do not increase the memory in use");
    emp_check(emp_test_own_allocation_count() == own, "Empennage allocates nothing for a theme change");

    const uint64_t all = emp_test_allocation_count();
    emp_check(emp_test_run(200) == EMP_OK && emp_test_allocation_count() == all, "the app is idle after the change");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
