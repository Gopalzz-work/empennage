/* Each case draws its frames and gives a sample of each part. The test looks at the number of samples, and not at the
 * times. */

#include "../cases.h"
#include "../computer.h"

#include <empennage/testkit.h>

#include <math.h>
#include <string.h>

enum { FRAMES = 2, KEYS_MAX = 64 };

typedef struct counter {
    char keys[KEYS_MAX][32];
    unsigned int counts[KEYS_MAX];
    size_t count;
    bool valid;
} counter_t;

static void count_sample(const char *key, double value, void *user_data)
{
    counter_t *counter = user_data;
    size_t index = 0;
    while (index < counter->count && strcmp(counter->keys[index], key) != 0) {
        index++;
    }
    if (index == KEYS_MAX) {
        counter->valid = false;
        return;
    }
    counter->count += index == counter->count ? 1U : 0U;
    (void)lv_snprintf(counter->keys[index], sizeof(counter->keys[index]), "%s", key);
    counter->counts[index]++;
    counter->valid = counter->valid && isfinite(value);
}

static unsigned int count_of(const counter_t *counter, const char *group, const char *name)
{
    char key[32];
    (void)lv_snprintf(key, sizeof(key), "%s.%s", group, name);
    for (size_t i = 0; i < counter->count; i++) {
        if (strcmp(counter->keys[i], key) == 0) {
            return counter->counts[i];
        }
    }
    return 0;
}

static void check_case(benchmark_app_t *app, const benchmark_case_t *used_case)
{
    counter_t counter = {.valid = true};
    app->user_data = &counter;
    const uint32_t frames = emp_test_frame_count();
    emp_check(benchmark_run_case(app, used_case, FRAMES) == EMP_OK && counter.valid, used_case->name);
    const uint32_t drawn = emp_test_frame_count() - frames;
    const unsigned int expected = LV_MAX(FRAMES / used_case->divisor, 1U);
    emp_check(count_of(&counter, used_case->key, "cpu") == expected, "each frame has a CPU time");
    if (used_case->draws) {
        emp_check(drawn >= expected && count_of(&counter, used_case->key, "frame") == expected &&
                      count_of(&counter, used_case->key, "layout") == expected,
                  "each frame of the case draws, and it has all parts");
    } else {
        emp_check(drawn == 0U && counter.count == 1U, "the case without a change draws nothing");
    }
    emp_check(count_of(&counter, used_case->key, "gpu") == 0U && count_of(&counter, used_case->key, "driver") == 0U,
              "without the Vulkan library, there is no GPU time");
}

static void run_scene(const scene_ui_t *ui)
{
    static benchmark_app_t app;
    const emp_test_desc_t desc = {.width = SCENE_WIDTH, .height = SCENE_HEIGHT};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    app = (benchmark_app_t){.ui = ui, .display = lv_obj_get_display(screen), .add_sample = count_sample};
    emp_check(ui->start(app.display) == EMP_OK && ui->create(screen, &app.scene) == EMP_OK, "the scene is complete");
    benchmark_take_control(app.display);
    counter_t counter = {.valid = true};
    app.user_data = &counter;
    emp_check(benchmark_draw(&app) == EMP_OK && counter.count == 0U, "the first image is not a sample");
    for (size_t i = 0; i < CASE_COUNT; i++) {
        check_case(&app, &benchmark_cases[i]);
    }
    emp_check(benchmark_run_case(&app, &benchmark_cases[0], 0) == EMP_ERROR_INVALID_ARGUMENT &&
                  benchmark_run_case(&app, &benchmark_cases[0], FRAMES_MAX + 1U) == EMP_ERROR_INVALID_ARGUMENT,
              "a case has 1 to 1000 frames");
    lv_obj_delete(app.scene.page);
    app.user_data = &counter;
    emp_check(benchmark_run_buttons(&app, 1) == EMP_OK && count_of(&counter, "buttons", "create") == 1U &&
                  count_of(&counter, "buttons", "layout") == 1U && lv_obj_get_child_count(screen) == 0U,
              "the app makes the new buttons and deletes them");
    ui->stop();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    char text[256] = "";
    emp_check(computer_start_clocks() && computer_thread_time() > 0U && computer_process_time() > 0U,
              "the system has the clocks");
    emp_check(computer_private_memory() > 0U, "the system gives the memory of the process");
    computer_cpu_name(text, sizeof(text));
    emp_check(text[0] != '\0', "the CPU has a name");
    computer_system_name(text, sizeof(text));
    emp_check(text[0] != '\0', "the system has a name");
    run_scene(&scene_empennage);
    run_scene(&scene_lvgl);
    return emp_check_exit_code();
}
