/* Equal styles share memory, and a steady frame allocates nothing in Empennage. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>

enum { WIDGET_COUNT = 50 };

static lv_obj_t *add_widget(void)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_set_pos(widget, 40, 40);
    return widget;
}

/* Returns the number of allocations in Empennage for the style of one more widget. */
static uint64_t count_apply(const emp_style_t *style)
{
    lv_obj_t *widget = add_widget();
    const uint64_t before = emp_test_own_allocation_count();
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    return emp_test_own_allocation_count() - before;
}

static void check_sharing(void)
{
    static const emp_style_t first = {.name = "tile", .pad = 4, .bg = EMP_BLUE_500, .hover = {.bg = EMP_BLUE_600}};
    const emp_style_t equal = {.name = "tile", .bg = EMP_BLUE_500, .pad = 4, .hover = {.bg = EMP_BLUE_600}};
    const emp_style_t different = {.name = "tile", .pad = 4, .bg = EMP_BLUE_500, .hover = {.bg = EMP_BLUE_700}};
    const uint64_t new_style = count_apply(&first);
    const uint64_t shared_style = count_apply(&equal);
    emp_check(shared_style < new_style, "an equal style needs less memory than a new style");
    emp_check(count_apply(&different) == new_style, "a different style has its own memory");
    uint64_t total = 0;
    for (int i = 0; i < WIDGET_COUNT; i++) {
        total += count_apply(&equal);
    }
    emp_check(total == WIDGET_COUNT * shared_style, "each widget with an equal style needs only its own part");

    lv_obj_t *widget = add_widget();
    emp_check(emp_style_apply(widget, &first) == EMP_OK, "the widget accepts the style");
    const uint64_t before = emp_test_allocation_count();
    emp_check(emp_style_apply(widget, &equal) == EMP_OK, "the widget accepts the same style again");
    emp_check(emp_test_allocation_count() == before, "the same style again needs no memory");
}

static void check_steady_frames(void)
{
    static const emp_style_t style = {.pad = 2, .bg = EMP_SKY_100, .border = 1, .border_color = EMP_SKY_600,
                                      .radius = EMP_RADIUS_LG, .shadow = EMP_SHADOW_MD, .opacity = 90,
                                      .text_size = EMP_TEXT_SM};
    lv_obj_t *widget = add_widget();
    lv_obj_t *label = lv_label_create(widget);
    lv_label_set_text_static(label, "Steady");
    emp_check(emp_style_apply(widget, &style) == EMP_OK, "the widget accepts the style");
    emp_check(emp_test_run(100) == EMP_OK, "the app draws the first frames");

    uint64_t all = emp_test_allocation_count();
    emp_check(emp_test_run(200) == EMP_OK, "the app runs without a change");
    emp_check(emp_test_allocation_count() == all, "an idle frame allocates nothing");

    const uint64_t own = emp_test_own_allocation_count();
    uint64_t frame_allocations = 0;
    bool is_equal = true;
    for (int i = 0; i < 20; i++) {
        const uint32_t frames = emp_test_frame_count();
        all = emp_test_allocation_count();
        (void)lv_obj_invalidate(widget);
        emp_check(emp_style_apply(widget, &style) == EMP_OK, "the app applies the same style in each frame");
        emp_check(emp_test_run(50) == EMP_OK && emp_test_frame_count() > frames, "the app draws the widget again");
        const uint64_t allocations = emp_test_allocation_count() - all;
        is_equal = is_equal && (i == 0 || allocations == frame_allocations);
        frame_allocations = allocations;
    }
    emp_check(emp_test_own_allocation_count() == own, "Empennage allocates nothing in a frame that draws");
    emp_check(is_equal, "each frame needs the same number of draw tasks");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_sharing();
    lv_obj_clean(emp_test_screen());
    check_steady_frames();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
