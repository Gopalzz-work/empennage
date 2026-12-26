#include "results.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char file_header[] = "empennage-benchmark 1";

/* --- Samples --- */

static series_t *find_series(samples_t *samples, const char *key)
{
    for (size_t i = 0; i < samples->count; i++) {
        if (strcmp(samples->series[i].key, key) == 0) {
            return &samples->series[i];
        }
    }
    if (samples->count == SERIES_MAX || strlen(key) >= KEY_SIZE) {
        return NULL;
    }
    series_t *series = &samples->series[samples->count];
    samples->count++;
    *series = (series_t){0};
    (void)snprintf(series->key, sizeof(series->key), "%s", key);
    return series;
}

bool samples_add(samples_t *samples, const char *key, double value)
{
    enum { FIRST_CAPACITY = 256 };
    series_t *series = find_series(samples, key);
    if (series == NULL || !isfinite(value)) {
        return false;
    }
    if (series->count == series->capacity) {
        const size_t capacity = series->capacity > 0U ? series->capacity * 2U : (size_t)FIRST_CAPACITY;
        if (capacity > SIZE_MAX / sizeof(*series->values)) {
            return false;
        }
        double *values = realloc(series->values, capacity * sizeof(*values));
        if (values == NULL) {
            return false;
        }
        series->values = values;
        series->capacity = capacity;
    }
    series->values[series->count] = value;
    series->count++;
    return true;
}

bool samples_end_run(samples_t *samples)
{
    for (size_t i = 0; i < samples->count; i++) {
        series_t *series = &samples->series[i];
        const size_t last_end = series->run_count > 0U ? series->run_ends[series->run_count - 1U] : 0U;
        if (series->count == last_end) {
            continue;
        }
        if (series->run_count == RUNS_MAX) {
            return false;
        }
        series->run_ends[series->run_count] = series->count;
        series->run_count++;
    }
    return true;
}

void samples_release(samples_t *samples)
{
    for (size_t i = 0; i < samples->count; i++) {
        free(samples->series[i].values);
    }
    samples->count = 0;
}

/* --- Summaries --- */

static int compare_values(const void *first, const void *second)
{
    const double a = *(const double *)first;
    const double b = *(const double *)second;
    return (a > b) - (a < b);
}

/* The values must be sorted, and count must not be 0. */
static double median_of(const double *values, size_t count)
{
    const size_t middle = count / 2U;
    return count % 2U == 1U ? values[middle] : (values[middle - 1U] + values[middle]) / 2.0;
}

/* medians has the sorted medians of all runs. */
static void find_noise(summary_t *summary, const double *medians, size_t count)
{
    size_t first = 0;
    size_t last = count - 1U;
    if (count >= RUNS_FOR_COMPARISON) {
        const double middle = median_of(medians, count);
        if (medians[last] - middle >= middle - medians[first]) {
            last--;
        } else {
            first++;
        }
    }
    summary->best = medians[0];
    summary->noise = summary->best > 0.0 ? (medians[last] - medians[first]) / summary->best : 0.0;
}

static summary_t summarize(series_t *series)
{
    summary_t summary = {0};
    (void)memcpy(summary.key, series->key, sizeof(summary.key));
    if (series->run_count == 0U) {
        return summary;
    }
    double medians[RUNS_MAX];
    size_t start = 0;
    for (size_t i = 0; i < series->run_count; i++) {
        const size_t count = series->run_ends[i] - start;
        qsort(series->values + start, count, sizeof(*series->values), compare_values);
        medians[i] = median_of(series->values + start, count);
        start = series->run_ends[i];
    }
    qsort(medians, series->run_count, sizeof(medians[0]), compare_values);
    find_noise(&summary, medians, series->run_count);
    qsort(series->values, series->count, sizeof(*series->values), compare_values);
    summary.median = median_of(series->values, series->count);
    summary.percentile99 = series->values[(series->count * 99U + 99U) / 100U - 1U];
    return summary;
}

void results_summarize(results_t *results, samples_t *samples)
{
    results->count = 0;
    for (size_t i = 0; i < samples->count; i++) {
        results->summaries[i] = summarize(&samples->series[i]);
        results->count++;
    }
}

/* --- Search --- */

bool results_set_info(results_t *results, const char *key, const char *text)
{
    size_t index = 0;
    while (index < results->info_count && strcmp(results->infos[index].key, key) != 0) {
        index++;
    }
    if (index == INFO_MAX) {
        return false;
    }
    results->info_count += index == results->info_count ? 1U : 0U;
    (void)snprintf(results->infos[index].key, KEY_SIZE, "%s", key);
    (void)snprintf(results->infos[index].text, INFO_SIZE, "%s", text);
    return true;
}

const char *results_info(const results_t *results, const char *key)
{
    for (size_t i = 0; i < results->info_count; i++) {
        if (strcmp(results->infos[i].key, key) == 0) {
            return results->infos[i].text;
        }
    }
    return NULL;
}

const summary_t *results_find(const results_t *results, const char *key)
{
    for (size_t i = 0; i < results->count; i++) {
        if (strcmp(results->summaries[i].key, key) == 0) {
            return &results->summaries[i];
        }
    }
    return NULL;
}

/* --- File --- */

bool results_save(const results_t *results, const char *path)
{
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        return false;
    }
    bool written = fprintf(file, "%s\n", file_header) > 0;
    for (size_t i = 0; i < results->info_count; i++) {
        written = fprintf(file, "info %s %s\n", results->infos[i].key, results->infos[i].text) > 0 && written;
    }
    for (size_t i = 0; i < results->count; i++) {
        const summary_t *summary = &results->summaries[i];
        written = fprintf(file, "value %s %.6f %.6f %.6f %.6f\n", summary->key, summary->median,
                          summary->percentile99, summary->best, summary->noise) > 0 && written;
    }
    return fclose(file) == 0 && written;
}

/* Reads a number and moves text to the character after it. */
static bool read_number(const char **text, double *number)
{
    char *end = NULL;
    *number = strtod(*text, &end);
    const bool found = end != *text && isfinite(*number) && *number >= 0.0;
    *text = end;
    return found;
}

/* rest is the line after its first word. */
static bool load_line(results_t *results, bool is_info, char *rest)
{
    char *separator = strchr(rest, ' ');
    if (separator == NULL || separator == rest || separator - rest >= KEY_SIZE) {
        return false;
    }
    const size_t key_length = (size_t)(separator - rest);
    *separator = '\0';
    const char *text = separator + 1;
    if (is_info) {
        return results_set_info(results, rest, text);
    }
    if (results->count == SERIES_MAX) {
        return false;
    }
    summary_t *summary = &results->summaries[results->count];
    (void)memcpy(summary->key, rest, key_length + 1U);
    results->count++;
    return read_number(&text, &summary->median) && read_number(&text, &summary->percentile99) &&
           read_number(&text, &summary->best) && read_number(&text, &summary->noise) && *text == '\0';
}

bool results_load(results_t *results, const char *path)
{
    enum { LINES_MAX = 1 + INFO_MAX + SERIES_MAX };
    static const char info_word[] = "info ";
    static const char value_word[] = "value ";
    *results = (results_t){0};
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }
    char line[KEY_SIZE + INFO_SIZE + 16];
    bool valid = fgets(line, sizeof(line), file) != NULL && strncmp(line, file_header, strlen(file_header)) == 0;
    for (int i = 0; i < LINES_MAX && valid && fgets(line, sizeof(line), file) != NULL; i++) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, info_word, strlen(info_word)) == 0) {
            valid = load_line(results, true, line + strlen(info_word));
        } else {
            valid = strncmp(line, value_word, strlen(value_word)) == 0 &&
                    load_line(results, false, line + strlen(value_word));
        }
    }
    valid = valid && ferror(file) == 0 && results->count > 0U;
    (void)fclose(file); /* The program only read the file. */
    return valid;
}

/* --- Regression --- */

double results_limit(const summary_t *stored, const summary_t *current)
{
    const double noise = stored->noise > current->noise ? stored->noise : current->noise;
    return 2.0 * noise > REGRESSION_LIMIT_MIN ? 2.0 * noise : REGRESSION_LIMIT_MIN;
}

static bool is_above(const summary_t *stored, const summary_t *current, double limit)
{
    return current->best > stored->best * (1.0 + limit) && current->best > stored->best + REGRESSION_STEP_MIN;
}

bool results_is_regression(const summary_t *stored, const summary_t *current)
{
    return is_above(stored, current, results_limit(stored, current));
}

bool results_is_uncertain(const summary_t *stored, const summary_t *current)
{
    return !results_is_regression(stored, current) && is_above(stored, current, REGRESSION_LIMIT_MIN);
}

static bool ends_with(const char *text, const char *end)
{
    const size_t length = strlen(text);
    const size_t end_length = strlen(end);
    return length >= end_length && strcmp(text + length - end_length, end) == 0;
}

bool results_is_checked(const char *key)
{
    static const char *const ends[] = {".cpu", ".gpu", ".startup.total", ".memory.start", ".memory.end",
                                       ".buttons.create", ".buttons.layout"};
    for (size_t i = 0; i < sizeof(ends) / sizeof(ends[0]); i++) {
        if (ends_with(key, ends[i])) {
            return true;
        }
    }
    return false;
}

const char *results_find_difference(const results_t *stored, const results_t *current)
{
    static const char *const keys[] = {"cpu", "gpu", "window", "present"};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        const char *first = results_info(stored, keys[i]);
        const char *second = results_info(current, keys[i]);
        if (first == NULL || second == NULL || strcmp(first, second) != 0) {
            return keys[i];
        }
    }
    return NULL;
}
