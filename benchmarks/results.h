/* Results: the samples of several runs, their summaries, the result file and the search for a regression. */

#ifndef BENCHMARK_RESULTS_H
#define BENCHMARK_RESULTS_H

#include <stdbool.h>
#include <stddef.h>

enum {
    KEY_SIZE = 48,
    INFO_SIZE = 256,
    INFO_MAX = 16,
    SERIES_MAX = 128, /* the values of the two scenes */
    RUNS_MAX = 20
};

/* --- Samples --- */

/* All samples of one value, for example "lvgl.scroll.cpu", in the order of the runs */
typedef struct series {
    char key[KEY_SIZE];
    double *values;
    size_t count;
    size_t capacity;
    size_t run_ends[RUNS_MAX]; /* the count at the end of each run */
    size_t run_count;
} series_t;

typedef struct samples {
    series_t series[SERIES_MAX];
    size_t count;
} samples_t;

/* Return false if there is no memory or a limit is reached. */
bool samples_add(samples_t *samples, const char *key, double value);

/* Call it after each run of a program. A series without a new sample does not count the run. */
bool samples_end_run(samples_t *samples);

void samples_release(samples_t *samples);

/* --- Results --- */

typedef struct summary {
    char key[KEY_SIZE];
    double median;       /* of all samples */
    double percentile99; /* 99 percent of the samples are not larger. */
    double best;         /* the smallest median of a run. Other programs can only make a run slower, thus this value
                          * changes less than the median. The search for a regression uses it. */
    double noise;        /* the largest median of a run minus the smallest one, as a part of best. 0.1 is 10 percent. With
                          * three runs or more, the run that is the most different does not count. */
} summary_t;

typedef struct info {
    char key[KEY_SIZE];
    char text[INFO_SIZE];
} info_t;

typedef struct results {
    info_t infos[INFO_MAX];
    size_t info_count;
    summary_t summaries[SERIES_MAX];
    size_t count;
} results_t;

/* Changes the order of the samples in each series. */
void results_summarize(results_t *results, samples_t *samples);

/* Replaces an earlier text. A text that is too long is cut. Returns false if there is no place. */
bool results_set_info(results_t *results, const char *key, const char *text);

/* Return NULL if there is no such value. */
const char *results_info(const results_t *results, const char *key);
const summary_t *results_find(const results_t *results, const char *key);

/* --- File --- */

/* The file is text. Each line has one information or one summary. */
bool results_save(const results_t *results, const char *path);

/* Returns false if the program cannot read the file, or if its format is wrong. */
bool results_load(results_t *results, const char *path);

/* --- Regression --- */

/* The limit is the largest permitted increase of best, as a part of the stored value. It is two times the larger noise of
 * the two values, but not less than REGRESSION_LIMIT_MIN. An increase of REGRESSION_STEP_MIN or less, in ms or MB, is never
 * a regression, because the clock has steps. docs/benchmark.md gives the reasons. */
#define REGRESSION_LIMIT_MIN 0.05
#define REGRESSION_STEP_MIN 0.01

/* Fewer runs do not show the noise. */
enum { RUNS_FOR_COMPARISON = 3 };

double results_limit(const summary_t *stored, const summary_t *current);
bool results_is_regression(const summary_t *stored, const summary_t *current);

/* Returns true if the value is larger than the smallest limit permits, but the noise is too large for a decision. */
bool results_is_uncertain(const summary_t *stored, const summary_t *current);

/* Returns true for a value that must not increase: the CPU time and the GPU time of a frame, the startup time, the memory
 * and the time for new buttons. The other values only explain them. */
bool results_is_checked(const char *key);

/* Returns the key of the first information that prevents a comparison, for example "cpu", or NULL. */
const char *results_find_difference(const results_t *stored, const results_t *current);

#endif
