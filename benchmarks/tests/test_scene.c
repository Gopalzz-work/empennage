/* The two versions of the scene have the same widgets, the same layout and the same look. Otherwise a comparison of their
 * times has no meaning. */

#include "../scene.h"

#include <emp_internal/platform.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <stdint.h>
#include <stdlib.h>

enum {
    PIXEL_COUNT = SCENE_WIDTH * SCENE_HEIGHT,
    TOLERANCE = 3 /* of 255. The two scenes round the mixed colors in a different way. */
};

typedef struct snapshot {
    uint8_t *pixels;
    uint32_t visible;
    uint32_t widgets;
    uint32_t place_hash; /* of the areas of all widgets */
} snapshot_t;

static lv_obj_tree_walk_res_t look_at(lv_obj_t *widget, void *user_data)
{
    snapshot_t *snapshot = user_data;
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    const int32_t values[] = {area.x1, area.y1, area.x2, area.y2};
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        snapshot->place_hash = (snapshot->place_hash ^ (uint32_t)values[i]) * 16777619U;
    }
    snapshot->widgets++;
    snapshot->visible += lv_obj_is_visible(widget) ? 1U : 0U;
    return LV_OBJ_TREE_WALK_NEXT;
}

static void take(scene_t *scene, snapshot_t *snapshot)
{
    emp_check(emp_test_run(300) == EMP_OK, "the scene draws its frames");
    snapshot->widgets = snapshot->visible = snapshot->place_hash = 0;
    lv_obj_tree_walk(scene->page, look_at, snapshot);
    emp_check(emp_platform_renderer()->read_frame(lv_obj_get_display(scene->page), snapshot->pixels,
                                                  (size_t)PIXEL_COUNT * 4U) == EMP_OK,
              "the test reads the image");
}

/* Returns the number of pixels with a larger difference than the tolerance. */
static uint32_t count_differences(const snapshot_t *first, const snapshot_t *second)
{
    uint32_t count = 0;
    for (size_t i = 0; i < PIXEL_COUNT; i++) {
        bool equal = true;
        for (size_t channel = 0; channel < 3; channel++) {
            const int difference = first->pixels[i * 4U + channel] - second->pixels[i * 4U + channel];
            equal = equal && abs(difference) <= TOLERANCE;
        }
        count += equal ? 0U : 1U;
    }
    return count;
}

/* The images of one version: the start, some buttons with the states, and the dark theme after a scroll */
enum { SNAPSHOT_COUNT = 3 };

static void show(const scene_ui_t *ui, snapshot_t snapshots[SNAPSHOT_COUNT])
{
    static const lv_state_t states[] = {LV_STATE_HOVERED, LV_STATE_PRESSED, LV_STATE_FOCUS_KEY, LV_STATE_DISABLED};
    const emp_test_desc_t desc = {.width = SCENE_WIDTH, .height = SCENE_HEIGHT};
    static scene_t scene;
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    emp_check(ui->start(lv_obj_get_display(screen)) == EMP_OK && ui->create(screen, &scene) == EMP_OK,
              "the scene has all widgets");
    take(&scene, &snapshots[0]);
    for (size_t i = 0; i < 8; i++) {
        lv_obj_set_state(scene.buttons[i], states[i / 2U], true);
    }
    take(&scene, &snapshots[1]);
    emp_check(ui->set_dark(true) == EMP_OK, "the scene changes to the dark theme");
    lv_obj_scroll_to_y(scene.page, 100, LV_ANIM_OFF);
    take(&scene, &snapshots[2]);
    lv_obj_delete(scene.page);
    ui->stop();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    snapshot_t snapshots[2][SNAPSHOT_COUNT] = {0};
    bool has_memory = true;
    for (size_t i = 0; i < SNAPSHOT_COUNT; i++) {
        snapshots[0][i].pixels = malloc((size_t)PIXEL_COUNT * 4U);
        snapshots[1][i].pixels = malloc((size_t)PIXEL_COUNT * 4U);
        has_memory = has_memory && snapshots[0][i].pixels != NULL && snapshots[1][i].pixels != NULL;
    }
    emp_check(has_memory, "the test has memory for the images");
    if (has_memory) {
        show(&scene_empennage, snapshots[0]);
        show(&scene_lvgl, snapshots[1]);
        emp_check(snapshots[0][0].visible == SCENE_VISIBLE_WIDGETS && SCENE_VISIBLE_WIDGETS >= 1000,
                  "1000 widgets or more are visible");
    }
    for (size_t i = 0; i < SNAPSHOT_COUNT && has_memory; i++) {
        const snapshot_t *first = &snapshots[0][i];
        const snapshot_t *second = &snapshots[1][i];
        emp_check(first->widgets == second->widgets && first->visible == second->visible,
                  "the two scenes have the same number of widgets");
        emp_check(first->place_hash == second->place_hash, "each widget has the same place in the two scenes");
        emp_check(count_differences(first, second) == 0U, "the two scenes look equal");
    }
    for (size_t i = 0; i < SNAPSHOT_COUNT; i++) {
        free(snapshots[0][i].pixels);
        free(snapshots[1][i].pixels);
    }
    return emp_check_exit_code();
}
