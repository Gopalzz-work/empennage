/* The report shows where the start time goes, and a comparison accepts a result that is older than these parts. All numbers
 * are examples and not measurements. */

#include "../report.h"
#include "../startup.h"

#include <empennage/testkit.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TEXT_SIZE = 32768, RUNS = 3 };

static const char path[] = "benchmark-test-report.txt";
static const uint64_t ms = 1000000U;

/* One start of 392 ms. Its steps need 262, 40, 30 and 60 ms. */
static startup_times_t example_times(void)
{
    return (startup_times_t){
        .begin = 1000 * ms,
        .sdl_begin = 1002 * ms,
        .sdl_end = 1062 * ms,
        .first_call = 1082 * ms,
        .device_made = 1182 * ms,
        .started = 1262 * ms,
        .opened = 1302 * ms,
        .created = 1332 * ms,
        .placed = 1342 * ms,
        .presented = 1372 * ms,
        .shown = 1392 * ms,
        .pipelines = 50 * ms,
    };
}

typedef struct output {
    samples_t *samples;
    const char *scene;
    bool complete;
} output_t;

static void add_sample(const char *key, double value, void *user_data)
{
    output_t *output = user_data;
    char name[KEY_SIZE];
    (void)snprintf(name, sizeof(name), "%s.%s", output->scene, key);
    output->complete = samples_add(output->samples, name, value) && output->complete;
}

static void add_runs(const startup_times_t runs[RUNS], results_t *results)
{
    static samples_t samples;
    for (size_t run = 0; run < RUNS; run++) {
        static const char *const scenes[] = {"empennage", "lvgl"};
        for (size_t i = 0; i < 2; i++) {
            output_t output = {.samples = &samples, .scene = scenes[i], .complete = true};
            startup_add_samples(&runs[run], add_sample, &output);
            emp_check(output.complete, "the samples have a place");
        }
        emp_check(samples_end_run(&samples), "the run ends");
    }
    results_summarize(results, &samples);
    samples_release(&samples);
}

/* The image of each run needs 1 ms more than in the run before it, thus the second run is the median. */
static void add_similar_runs(const startup_times_t *times, results_t *results)
{
    startup_times_t runs[RUNS];
    for (size_t run = 0; run < RUNS; run++) {
        runs[run] = *times;
        runs[run].shown += run * ms;
    }
    add_runs(runs, results);
}

/* Returns the text that the function of the report wrote. */
static const char *read_text(void)
{
    static char text[TEXT_SIZE];
    FILE *file = fopen(path, "r");
    const size_t length = file != NULL ? fread(text, 1, sizeof(text) - 1U, file) : 0U;
    text[length] = '\0';
    emp_check(file != NULL && fclose(file) == 0 && length > 0U && length < sizeof(text) - 1U, "the report has a text");
    emp_check(remove(path) == 0, "the test removes its file");
    return text;
}

static const char *report_text(const results_t *results)
{
    FILE *file = fopen(path, "w");
    if (file != NULL) {
        report_write(file, results);
    }
    emp_check(file != NULL && fclose(file) == 0, "the test writes the report");
    return read_text();
}

/* Returns the median of the first scene, or a negative number if the row has no value. */
static double row_value(const char *text, const char *name)
{
    char start[64];
    (void)snprintf(start, sizeof(start), "\n%s ", name);
    const char *row = strstr(text, start);
    const char *value = row != NULL ? strchr(row, '|') : NULL;
    emp_check(value != NULL, name);
    if (value == NULL) {
        return -1.0;
    }
    char *end = NULL;
    const double number = strtod(value + 1, &end);
    return end != value + 1 ? number : -1.0;
}

static bool is_near(double value, double expected)
{
    return fabs(value - expected) < 0.001;
}

static double sum_rows(const char *text, const char *const *names, size_t count)
{
    double sum = 0.0;
    for (size_t i = 0; i < count; i++) {
        const double value = row_value(text, names[i]);
        emp_check(value >= 0.0, "the part has a value");
        sum += value;
    }
    return sum;
}

static void check_parts(void)
{
    static const char *const start_parts[] = {"    SDL3", "    LVGL and fonts", "    Vulkan device", "    pipelines",
                                              "    other parts"};
    static const char *const image_parts[] = {"    first layout", "    first frame", "    image on the screen"};
    static results_t results;
    const startup_times_t times = example_times();
    add_similar_runs(&times, &results);
    const char *text = report_text(&results);
    emp_check(is_near(row_value(text, "Until the first image"), 393.0), "the full time");
    emp_check(is_near(row_value(text, "    SDL3"), 60.0), "SDL3");
    emp_check(is_near(row_value(text, "    LVGL and fonts"), 20.0), "the fonts are ready before the first Vulkan call");
    emp_check(is_near(row_value(text, "    Vulkan device"), 100.0), "the device");
    emp_check(is_near(row_value(text, "    pipelines"), 50.0), "the pipelines");
    emp_check(is_near(row_value(text, "    other parts"), 32.0), "2 ms before SDL3, and 30 ms after the device");
    emp_check(is_near(row_value(text, "    first layout"), 10.0), "the layout");
    emp_check(is_near(row_value(text, "    first frame"), 30.0), "the frame");
    emp_check(is_near(row_value(text, "    image on the screen"), 21.0), "the image");
    const double start = row_value(text, "  start of the library");
    const double image = row_value(text, "  first image");
    emp_check(is_near(start, 262.0) && is_near(image, 61.0), "the steps have the same meaning as before");
    emp_check(fabs(sum_rows(text, start_parts, 5) / start - 1.0) < 0.05, "the parts of the start are complete");
    emp_check(fabs(sum_rows(text, image_parts, 3) / image - 1.0) < 0.05, "the parts of the image are complete");
    emp_check(strstr(text, "the parts of") == NULL, "the report has no warning");
}

/* In each run, a different part is slow. No median has this time, but the median of the full start has it. */
static void check_uneven_runs(void)
{
    static results_t results;
    startup_times_t runs[RUNS];
    for (size_t run = 0; run < RUNS; run++) {
        runs[run] = example_times();
        startup_times_t *times = &runs[run];
        times->started += 100 * ms;
        times->opened += 100 * ms;
        times->created += 100 * ms;
        times->placed += 100 * ms;
        times->presented += 100 * ms;
        times->shown += 100 * ms;
        times->device_made += run < 2 ? 100 * ms : 0U;
        times->first_call += run < 1 ? 100 * ms : 0U;
    }
    add_runs(runs, &results);
    const char *text = report_text(&results);
    emp_check(is_near(row_value(text, "  start of the library"), 362.0), "each start needs 362 ms");
    emp_check(strstr(text, "empennage: the parts of \"start of the library\" are 27.6 % less") != NULL,
              "the report says that the sum of the medians is 262 ms");
    emp_check(strstr(text, "the parts of \"first image\"") == NULL, "the parts of the image have no difference");
}

/* The library that measures Vulkan can be missing. The other values stay correct. */
static void check_missing_library(void)
{
    static const char *const missing[] = {"    LVGL and fonts", "    Vulkan device", "    pipelines", "    other parts",
                                          "    first frame", "    image on the screen"};
    static results_t results;
    startup_times_t times = example_times();
    times.first_call = 0;
    times.device_made = 0;
    times.presented = 0;
    times.pipelines = 0;
    add_similar_runs(&times, &results);
    const char *text = report_text(&results);
    for (size_t i = 0; i < sizeof(missing) / sizeof(missing[0]); i++) {
        emp_check(row_value(text, missing[i]) < 0.0, "a value without a measurement is not available");
    }
    emp_check(is_near(row_value(text, "    SDL3"), 60.0) && is_near(row_value(text, "    first layout"), 10.0),
              "SDL3 and the layout need no Vulkan library");
    emp_check(is_near(row_value(text, "  start of the library"), 262.0), "the steps need no Vulkan library");
}

/* A result of version 1.0 has only the five values of the steps. */
static void check_old_result(void)
{
    static const char old_file[] = "empennage-benchmark 1\n"
                                   "info cpu Example CPU 9\n"
                                   "value empennage.startup.start 250.0 250.0 250.0 0.0\n"
                                   "value empennage.startup.window 40.0 40.0 40.0 0.0\n"
                                   "value empennage.startup.create 30.0 30.0 30.0 0.0\n"
                                   "value empennage.startup.image 60.0 60.0 60.0 0.0\n"
                                   "value empennage.startup.total 300.0 300.0 300.0 0.0\n"
                                   "value lvgl.startup.total 392.0 392.0 392.0 0.0\n";
    static results_t stored;
    static results_t current;
    FILE *file = fopen(path, "w");
    emp_check(file != NULL && fputs(old_file, file) >= 0 && fclose(file) == 0, "the test writes the old result");
    emp_check(results_load(&stored, path), "the program reads an old result");
    const startup_times_t times = example_times();
    add_similar_runs(&times, &current);
    file = fopen(path, "w");
    const size_t regressions = file != NULL ? report_compare(file, &stored, &current) : 0U;
    emp_check(file != NULL && fclose(file) == 0, "the test writes the comparison");
    const char *text = read_text();
    emp_check(regressions == 1U, "the start of Empennage is slower than in the old result");
    emp_check(strstr(text, "empennage.startup.total") != NULL && strstr(text, "lvgl.startup.total") != NULL,
              "the comparison has the values that both results have");
    emp_check(strstr(text, "startup.start.sdl") == NULL, "a part of the start is never a regression");
}

int main(void)
{
    check_parts();
    check_uneven_runs();
    check_missing_library();
    check_old_result();
    return emp_check_exit_code();
}
