#include "report.h"
#include "cases.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct row {
    const char *key; /* the end of the key, after the case */
    const char *name;
} row_t;

/* The names of frame_part_keys */
static const char *const frame_names[PART_COUNT] = {
    [PART_FRAME] = "Frame",
    [PART_CPU] = "CPU, UI thread",
    [PART_CHANGE] = "  calls of the app, styles",
    [PART_TIMERS] = "  events and transitions",
    [PART_LAYOUT] = "  layout",
    [PART_DRAW] = "  record the frame",
    [PART_DRIVER] = "  Vulkan driver",
    [PART_THREADS] = "CPU, all threads",
    [PART_GPU] = "GPU",
};

static const row_t startup_rows[] = {
    {"total", "Until the first image"},
    {"start", "  start of the library"},
    {"start.sdl", "    SDL3"},
    {"start.fonts", "    LVGL and fonts"},
    {"start.device", "    Vulkan device"},
    {"start.pipelines", "    pipelines"},
    {"start.other", "    other parts"},
    {"window", "  window"},
    {"create", "  new widgets"},
    {"image", "  first image"},
    {"image.layout", "    first layout"},
    {"image.frame", "    first frame"},
    {"image.screen", "    image on the screen"},
};
enum { STARTUP_ROW_COUNT = sizeof(startup_rows) / sizeof(startup_rows[0]) };

/* The largest permitted difference between a step of the start and its parts */
#define PARTS_DIFFERENCE_MAX 0.05

static const row_t memory_rows[] = {{"start", "After the first image"}, {"end", "After all cases"}};

static const row_t button_rows[] = {{"create", "Create"}, {"layout", "First layout"}};

static const scene_ui_t *const scenes[] = {&scene_empennage, &scene_lvgl};
enum { SCENE_COUNT = sizeof(scenes) / sizeof(scenes[0]) };

static const summary_t *find(const results_t *results, size_t scene, const char *group, const char *key)
{
    char name[KEY_SIZE];
    (void)snprintf(name, sizeof(name), "%s.%s.%s", scenes[scene]->key, group, key);
    return results_find(results, name);
}

static void write_head(FILE *file, const char *title, const char *unit)
{
    (void)fprintf(file, "\n%s\n%-27s", title, unit);
    for (size_t i = 0; i < SCENE_COUNT; i++) {
        (void)fprintf(file, " | %-10s median   99 %%  noise", scenes[i]->key);
    }
    (void)fprintf(file, "\n");
}

static void write_row(FILE *file, const results_t *results, const char *group, const row_t *row)
{
    (void)fprintf(file, "%-27s", row->name);
    for (size_t i = 0; i < SCENE_COUNT; i++) {
        const summary_t *summary = find(results, i, group, row->key);
        if (summary == NULL) {
            (void)fprintf(file, " | %31s", "not available");
        } else {
            (void)fprintf(file, " | %16.3f %7.3f %4.0f %%", summary->median, summary->percentile99,
                          summary->noise * 100.0);
        }
    }
    (void)fprintf(file, "\n");
}

static void write_table(FILE *file, const results_t *results, const char *group, const row_t *rows, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        write_row(file, results, group, &rows[i]);
    }
}

/* Each run has complete parts, but each row shows its own median. If a different part is slow in each run, the medians of
 * the parts do not have the time of the step. */
static void write_missing_part(FILE *file, const results_t *results, size_t scene, const row_t *step)
{
    const summary_t *all = find(results, scene, "startup", step->key);
    const size_t length = strlen(step->key);
    double sum = 0.0;
    for (size_t i = 0; i < STARTUP_ROW_COUNT; i++) {
        const row_t *row = &startup_rows[i];
        if (strncmp(row->key, step->key, length) == 0 && row->key[length] == '.') {
            const summary_t *part = find(results, scene, "startup", row->key);
            if (part == NULL) {
                return;
            }
            sum += part->median;
        }
    }
    if (all == NULL || all->median <= 0.0 || sum <= 0.0) { /* A step without parts has the sum 0. */
        return;
    }
    const double difference = sum / all->median - 1.0;
    if (fabs(difference) > PARTS_DIFFERENCE_MAX) {
        (void)fprintf(file, "%s: the parts of \"%s\" are %.1f %% %s than its value, because a different part was slow in "
                            "each run. Close other programs or use more runs.\n",
                      scenes[scene]->key, step->name + strspn(step->name, " "), fabs(difference) * 100.0,
                      difference < 0.0 ? "less" : "more");
    }
}

static void write_startup(FILE *file, const results_t *results)
{
    write_head(file, "Startup", "ms");
    write_table(file, results, "startup", startup_rows, STARTUP_ROW_COUNT);
    for (size_t scene = 0; scene < SCENE_COUNT; scene++) {
        for (size_t i = 0; i < STARTUP_ROW_COUNT; i++) {
            write_missing_part(file, results, scene, &startup_rows[i]);
        }
    }
}

static void write_frame_rate(FILE *file, const results_t *results, const char *group)
{
    (void)fprintf(file, "%-27s", "Frames in one second");
    for (size_t i = 0; i < SCENE_COUNT; i++) {
        const summary_t *frame = find(results, i, group, frame_part_keys[PART_FRAME]);
        if (frame == NULL || frame->median <= 0.0 || frame->percentile99 <= 0.0) {
            (void)fprintf(file, " | %31s", "not available");
        } else {
            (void)fprintf(file, " | %16.0f %7.0f       ", 1000.0 / frame->median, 1000.0 / frame->percentile99);
        }
    }
    (void)fprintf(file, "\n");
}

void report_write(FILE *file, const results_t *results)
{
    for (size_t i = 0; i < results->info_count; i++) {
        (void)fprintf(file, "%-10s %s\n", results->infos[i].key, results->infos[i].text);
    }
    (void)fprintf(file, "%-10s %d visible widgets, %d in the page\n", "scene", (int)SCENE_VISIBLE_WIDGETS,
                  (int)(SCENE_CARDS * SCENE_WIDGETS_IN_CARD + 1));
    for (size_t i = 0; i < CASE_COUNT; i++) {
        const benchmark_case_t *used_case = &benchmark_cases[i];
        write_head(file, used_case->name, "ms");
        if (used_case->draws) {
            write_frame_rate(file, results, used_case->key);
        }
        for (int part = 0; part < PART_COUNT; part++) {
            if (used_case->draws || part == PART_CPU) {
                write_row(file, results, used_case->key, &(row_t){frame_part_keys[part], frame_names[part]});
            }
        }
    }
    write_startup(file, results);
    write_head(file, "Private memory of the process", "MB");
    write_table(file, results, "memory", memory_rows, sizeof(memory_rows) / sizeof(memory_rows[0]));
    write_head(file, "1000 new buttons, CPU time", "ms");
    write_table(file, results, "buttons", button_rows, sizeof(button_rows) / sizeof(button_rows[0]));
}

/* --- Comparison --- */

static void write_changed_infos(FILE *file, const results_t *stored, const results_t *current)
{
    for (size_t i = 0; i < current->info_count; i++) {
        const char *old_text = results_info(stored, current->infos[i].key);
        if (old_text == NULL || strcmp(old_text, current->infos[i].text) != 0) {
            (void)fprintf(file, "%-10s changed from \"%s\" to \"%s\"\n", current->infos[i].key,
                          old_text != NULL ? old_text : "", current->infos[i].text);
        }
    }
}

static void write_notes(FILE *file, size_t others, size_t uncertain)
{
    if (others > 0U) {
        (void)fprintf(file, "%zu values of plain LVGL are also larger. The cause can be the computer, the renderer or "
                            "LVGL.\n", others);
    }
    if (uncertain > 0U) {
        (void)fprintf(file, "%zu values are uncertain: they are larger, but the noise is also large. Close other programs "
                            "or use more runs, and measure again.\n", uncertain);
    }
}

size_t report_compare(FILE *file, const results_t *stored, const results_t *current)
{
    size_t regressions = 0;
    size_t others = 0;
    size_t uncertain = 0;
    (void)fprintf(file, "\nComparison with the stored result, the best run of each\n");
    write_changed_infos(file, stored, current);
    (void)fprintf(file, "%-34s %10s %10s %8s %8s\n", "", "stored", "now", "change", "limit");
    for (size_t i = 0; i < current->count; i++) {
        const summary_t *now = &current->summaries[i];
        const summary_t *old = results_find(stored, now->key);
        if (!results_is_checked(now->key) || old == NULL || old->best <= 0.0) {
            continue;
        }
        const bool is_larger = results_is_regression(old, now);
        const bool is_uncertain = results_is_uncertain(old, now);
        const bool is_empennage = strncmp(now->key, scene_empennage.key, strlen(scene_empennage.key)) == 0;
        regressions += is_larger && is_empennage ? 1U : 0U;
        others += is_larger && !is_empennage ? 1U : 0U;
        uncertain += is_uncertain ? 1U : 0U;
        (void)fprintf(file, "%-34s %10.3f %10.3f %+6.1f %% %6.1f %%%s\n", now->key, old->best, now->best,
                      (now->best / old->best - 1.0) * 100.0, results_limit(old, now) * 100.0,
                      is_larger ? "  LARGER" : is_uncertain ? "  uncertain" : "");
    }
    write_notes(file, others, uncertain);
    (void)fprintf(file, "%zu regressions of Empennage\n", regressions);
    return regressions;
}
