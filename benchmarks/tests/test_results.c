/* The summaries, the result file and the search for a regression. All numbers are examples and not measurements. */

#include "../results.h"

#include <empennage/testkit.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

static bool is_near(double value, double expected)
{
    return fabs(value - expected) < 1e-6;
}

static bool add_run(samples_t *samples, const char *key, const double *values, size_t count)
{
    bool added = true;
    for (size_t i = 0; i < count; i++) {
        added = samples_add(samples, key, values[i]) && added;
    }
    return samples_end_run(samples) && added;
}

static void check_summary(void)
{
    static const double first[] = {3.0, 1.0, 2.0};
    static const double second[] = {4.0, 2.0, 30.0};
    static samples_t samples;
    static results_t results;
    emp_check(add_run(&samples, "a.cpu", first, 3) && add_run(&samples, "a.cpu", second, 3), "the samples have a place");
    for (int i = 1; i <= 200; i++) {
        emp_check(samples_add(&samples, "b.cpu", (double)i), "the series accepts more samples");
    }
    emp_check(samples_end_run(&samples), "the run ends");
    results_summarize(&results, &samples);
    const summary_t *a = results_find(&results, "a.cpu");
    const summary_t *b = results_find(&results, "b.cpu");
    emp_check(results.count == 2 && a != NULL && b != NULL, "each series has a summary");
    if (a != NULL && b != NULL) {
        emp_check(is_near(a->median, 2.5) && is_near(a->percentile99, 30.0), "one slow frame does not change the median");
        emp_check(is_near(a->best, 2.0) && is_near(a->noise, 1.0), "the noise comes from the medians 2 and 4 of the runs");
        emp_check(is_near(b->median, 100.5) && is_near(b->percentile99, 198.0) && is_near(b->noise, 0.0),
                  "one run has no noise");
    }
    static const double runs[] = {12.0, 50.0, 10.0, 11.0};
    bool added = true;
    for (size_t i = 0; i < 4; i++) {
        added = add_run(&samples, "c.cpu", &runs[i], 1) && added;
    }
    results_summarize(&results, &samples);
    const summary_t *c = results_find(&results, "c.cpu");
    emp_check(added && c != NULL && is_near(c->best, 10.0) && is_near(c->noise, 0.2),
              "one very slow run does not change the noise");
    emp_check(!samples_add(&samples, "a.cpu", (double)NAN), "a sample is a number");
    samples_release(&samples);
}

static void check_file(void)
{
    static const char path[] = "benchmark-test-result.txt";
    static results_t saved;
    static results_t loaded;
    saved.count = 1;
    saved.summaries[0] = (summary_t){.key = "a.cpu", .median = 1.25, .percentile99 = 2.5, .best = 1.125, .noise = 0.125};
    emp_check(results_set_info(&saved, "cpu", "Example CPU 9") && results_set_info(&saved, "gpu", "Example GPU"),
              "the results have the computer");
    emp_check(results_save(&saved, path) && results_load(&loaded, path), "the program reads its own file");
    const summary_t *summary = results_find(&loaded, "a.cpu");
    emp_check(summary != NULL && is_near(summary->median, 1.25) && is_near(summary->percentile99, 2.5) &&
                  is_near(summary->best, 1.125) && is_near(summary->noise, 0.125),
              "the file keeps the values");
    const char *cpu = results_info(&loaded, "cpu");
    emp_check(cpu != NULL && strcmp(cpu, "Example CPU 9") == 0, "the file keeps the computer");

    static const char *const damaged[] = {"", "text\n", "empennage-benchmark 1\n", "empennage-benchmark 1\nvalue a 1 2\n",
                                          "empennage-benchmark 1\nvalue a 1 2 3 x\n", "empennage-benchmark 1\nother a 1\n"};
    for (size_t i = 0; i < sizeof(damaged) / sizeof(damaged[0]); i++) {
        FILE *file = fopen(path, "w");
        emp_check(file != NULL && fputs(damaged[i], file) >= 0 && fclose(file) == 0, "the test writes a file");
        emp_check(!results_load(&loaded, path), "a damaged file is an error");
    }
    emp_check(remove(path) == 0 && !results_load(&loaded, path), "a missing file is an error");
}

static void check_regression(void)
{
    const summary_t stored = {.best = 10.0, .noise = 0.01};
    const summary_t noisy = {.best = 10.0, .noise = 0.2};
    const summary_t tiny = {.best = 0.002};
    emp_check(is_near(results_limit(&stored, &stored), 0.05), "the smallest limit is 5 percent");
    emp_check(is_near(results_limit(&stored, &noisy), 0.4) && is_near(results_limit(&noisy, &stored), 0.4),
              "the limit is two times the larger noise");
    emp_check(!results_is_regression(&stored, &(summary_t){.best = 10.4}), "a small increase is not a regression");
    emp_check(results_is_regression(&stored, &(summary_t){.best = 10.6}), "a larger increase is a regression");
    const summary_t larger = {.best = 13.0};
    emp_check(!results_is_regression(&noisy, &larger) && results_is_uncertain(&noisy, &larger),
              "an increase below the noise is uncertain, but no regression");
    emp_check(!results_is_uncertain(&stored, &larger) && !results_is_uncertain(&noisy, &(summary_t){.best = 10.4}),
              "a regression and a small increase are not uncertain");
    emp_check(!results_is_regression(&stored, &(summary_t){.best = 2.0}), "a faster program is not a regression");
    emp_check(!results_is_regression(&tiny, &(summary_t){.best = 0.004}), "a step of the clock is not a regression");
    emp_check(results_is_checked("empennage.scroll.cpu") && results_is_checked("lvgl.startup.total") &&
                  !results_is_checked("empennage.scroll.layout") && !results_is_checked("empennage.scroll.frame"),
              "only the main values can be a regression");
}

static void check_computer(void)
{
    static const char *const keys[] = {"cpu", "gpu", "window", "present"};
    static results_t stored;
    static results_t current;
    for (size_t i = 0; i < 4; i++) {
        emp_check(results_set_info(&stored, keys[i], "x") && results_set_info(&current, keys[i], "x"), "a text");
    }
    emp_check(results_find_difference(&stored, &current) == NULL, "the same computer permits a comparison");
    emp_check(results_set_info(&current, "driver", "new"), "a text");
    emp_check(results_find_difference(&stored, &current) == NULL, "a new driver permits a comparison");
    emp_check(results_set_info(&current, "gpu", "y"), "a text");
    const char *difference = results_find_difference(&stored, &current);
    emp_check(difference != NULL && strcmp(difference, "gpu") == 0, "a different GPU permits no comparison");
}

int main(void)
{
    check_summary();
    check_file();
    check_regression();
    check_computer();
    return emp_check_exit_code();
}
