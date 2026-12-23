/* The benchmark program. It starts itself again for each run, thus each run has its own startup time and memory.
 * docs/benchmark.md describes how to use it. */

#include "app.h"
#include "cases.h"
#include "computer.h"
#include "report.h"
#include "results.h"

#include <SDL3/SDL.h>
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { EXIT_REGRESSION = 2 };

typedef struct options {
    const char *program;
    const scene_ui_t *ui; /* This process is one run with this scene. NULL: it starts the runs. */
    uint32_t runs;
    uint32_t frames;
    const char *store;   /* the file to write, or NULL */
    const char *compare; /* the stored result, or NULL */
} options_t;

static const char usage[] =
    "empennage_benchmark [--runs <1 to 20>] [--frames <1 to 1000>] [--store <file>] [--compare <file>]\n"
    "Measures Empennage and plain LVGL with the same UI. It opens a window for each run.\n"
    "  --store    writes the result to a file\n"
    "  --compare  compares with a file of the same computer. The exit code is 2 after a regression.\n"
    "Both need 3 runs or more.\n";

/* --- Options --- */

static bool read_count(const char *text, uint32_t maximum, uint32_t *count)
{
    char *end = NULL;
    const long number = strtol(text, &end, 10);
    if (end == text || *end != '\0' || number < 1 || number > (long)maximum) {
        return false;
    }
    *count = (uint32_t)number;
    return true;
}

static bool read_option(options_t *options, const char *name, const char *value)
{
    if (strcmp(name, "--runs") == 0) {
        return read_count(value, RUNS_MAX, &options->runs);
    }
    if (strcmp(name, "--frames") == 0) {
        return read_count(value, FRAMES_MAX, &options->frames);
    }
    if (strcmp(name, "--store") == 0) {
        options->store = value;
        return true;
    }
    if (strcmp(name, "--compare") == 0) {
        options->compare = value;
        return true;
    }
    if (strcmp(name, "--scene") == 0) { /* only for the runs */
        options->ui = strcmp(value, scene_lvgl.key) == 0 ? &scene_lvgl : &scene_empennage;
        return true;
    }
    return false;
}

static bool read_options(int count, char **arguments, options_t *options)
{
    *options = (options_t){.program = arguments[0], .runs = 5, .frames = 200};
    for (int i = 1; i < count; i += 2) {
        if (i + 1 >= count || !read_option(options, arguments[i], arguments[i + 1])) {
            return false;
        }
    }
    return true;
}

static bool are_valid(const options_t *options)
{
    const bool compares = options->store != NULL || options->compare != NULL;
    return options->ui != NULL || !compares || options->runs >= RUNS_FOR_COMPARISON;
}

/* --- Runs --- */

static bool read_output_line(const char *line, const scene_ui_t *ui, samples_t *samples, results_t *results)
{
    static const char info[] = "info ";
    static const char sample[] = "sample ";
    char key[KEY_SIZE];
    const bool is_info = strncmp(line, info, sizeof(info) - 1U) == 0;
    if (!is_info && strncmp(line, sample, sizeof(sample) - 1U) != 0) {
        return false;
    }
    const char *start = line + (is_info ? sizeof(info) : sizeof(sample)) - 1U;
    const char *value = strchr(start, ' ');
    if (value == NULL) {
        return false;
    }
    const int key_length = (int)(value - start);
    if (is_info) {
        (void)snprintf(key, sizeof(key), "%.*s", key_length, start);
        return results_set_info(results, key, value + 1);
    }
    (void)snprintf(key, sizeof(key), "%s.%.*s", ui->key, key_length, start);
    return samples_add(samples, key, strtod(value + 1, NULL));
}

static bool read_output(char *text, const scene_ui_t *ui, samples_t *samples, results_t *results)
{
    bool valid = true;
    for (char *line = text; *line != '\0' && valid;) {
        const size_t length = strcspn(line, "\r\n");
        char *next = line + length + strspn(line + length, "\r\n");
        line[length] = '\0';
        valid = read_output_line(line, ui, samples, results);
        line = next;
    }
    return valid;
}

static bool run_scene(const options_t *options, const scene_ui_t *ui, samples_t *samples, results_t *results)
{
    char frames[16];
    (void)snprintf(frames, sizeof(frames), "%u", (unsigned int)options->frames);
    const char *const arguments[] = {options->program, "--scene", ui->key, "--frames", frames, NULL};
    SDL_Process *process = SDL_CreateProcess(arguments, true);
    if (process == NULL) {
        (void)fprintf(stderr, "The benchmark could not start itself: %s\n", SDL_GetError());
        return false;
    }
    int exit_code = EXIT_FAILURE;
    char *output = SDL_ReadProcess(process, NULL, &exit_code);
    SDL_DestroyProcess(process);
    const bool complete = output != NULL && exit_code == EXIT_SUCCESS && read_output(output, ui, samples, results);
    SDL_free(output);
    if (!complete) {
        (void)fprintf(stderr, "A run with %s failed.\n", ui->name);
    }
    return complete;
}

/* The scenes take turns, thus a slow change of the computer has the same effect on both. */
static bool run_all(const options_t *options, samples_t *samples, results_t *results)
{
    static const scene_ui_t *const scenes[] = {&scene_empennage, &scene_lvgl};
    for (uint32_t run = 0; run < options->runs; run++) {
        (void)fprintf(stderr, "Run %u of %u\n", (unsigned int)run + 1U, (unsigned int)options->runs);
        if (!run_scene(options, scenes[run % 2U], samples, results) ||
            !run_scene(options, scenes[(run + 1U) % 2U], samples, results) || !samples_end_run(samples)) {
            return false;
        }
    }
    return true;
}

/* --- Report --- */

static bool add_infos(const options_t *options, results_t *results)
{
    char text[INFO_SIZE];
    const int sdl = SDL_GetVersion();
    computer_cpu_name(text, sizeof(text));
    bool added = results_set_info(results, "cpu", text);
    computer_system_name(text, sizeof(text));
    added = results_set_info(results, "system", text) && added;
    (void)snprintf(text, sizeof(text), "Empennage %s, LVGL %d.%d.%d, SDL %d.%d.%d", BENCHMARK_VERSION,
                   LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH, SDL_VERSIONNUM_MAJOR(sdl),
                   SDL_VERSIONNUM_MINOR(sdl), SDL_VERSIONNUM_MICRO(sdl));
    added = results_set_info(results, "versions", text) && added;
    added = results_set_info(results, "build", BENCHMARK_BUILD) && added;
    (void)snprintf(text, sizeof(text), "%u, with %u frames for each case", (unsigned int)options->runs,
                   (unsigned int)options->frames);
    return results_set_info(results, "runs", text) && added;
}

static int compare(const char *path, const results_t *current)
{
    static results_t stored;
    if (!results_load(&stored, path)) {
        (void)fprintf(stderr, "The file %s is not a result of this benchmark.\n", path);
        return EXIT_FAILURE;
    }
    const char *difference = results_find_difference(&stored, current);
    if (difference != NULL) {
        (void)fprintf(stderr, "The stored result has a different value for \"%s\". Compare only results of the same "
                              "computer and the same window.\n", difference);
        return EXIT_FAILURE;
    }
    return report_compare(stdout, &stored, current) > 0U ? EXIT_REGRESSION : EXIT_SUCCESS;
}

static int measure(const options_t *options)
{
    static samples_t samples;
    static results_t results;
    const bool complete = add_infos(options, &results) && run_all(options, &samples, &results);
    if (complete) {
        results_summarize(&results, &samples);
    }
    samples_release(&samples);
    if (!complete) {
        return EXIT_FAILURE;
    }
    report_write(stdout, &results);
    /* The program reads the stored result first, because both options can name the same file. */
    const int exit_code = options->compare != NULL ? compare(options->compare, &results) : EXIT_SUCCESS;
    if (options->store != NULL && !results_save(&results, options->store)) {
        (void)fprintf(stderr, "The benchmark could not write the file %s.\n", options->store);
        return EXIT_FAILURE;
    }
    return exit_code;
}

static bool is_release_build(void)
{
#ifdef NDEBUG
    return true;
#else
    return false;
#endif
}

int main(int argument_count, char **arguments)
{
    const uint64_t start = SDL_GetTicksNS();
    options_t options;
    if (argument_count < 1 || !read_options(argument_count, arguments, &options) ||
        !are_valid(&options)) {
        (void)fputs(usage, stderr);
        return EXIT_FAILURE;
    }
    if (!is_release_build()) {
        (void)fprintf(stderr, "This is a debug build. Use a release build for a measurement.\n");
        return EXIT_FAILURE;
    }
    return options.ui != NULL ? benchmark_run_app(options.ui, options.frames, start) : measure(&options);
}
