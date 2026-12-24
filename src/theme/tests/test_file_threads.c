/* Two threads read theme files at the same time, before emp_start. The thread sanitizer finds shared data. */

#include <empennage/testkit.h>
#include <empennage/theme_file.h>

#include <SDL3/SDL_thread.h>
#include <stdio.h>
#include <string.h>

enum { THREAD_COUNT = 2, ROUND_COUNT = 300 };

/* Each thread has its own numbers. Returns the number of wrong results. */
static int SDLCALL read_files(void *user_data)
{
    const unsigned int *number = user_data;
    int wrong = 0;
    for (unsigned int i = 0; i < ROUND_COUNT; i++) {
        const unsigned int spacing = *number + i % 7U;
        char text[256];
        (void)snprintf(text, sizeof(text),
                       "{\"spacing\": {\"$type\": \"dimension\", \"$value\": \"{own.step}\"}, "
                       "\"own\": {\"step\": {\"$type\": \"dimension\", "
                       "\"$value\": {\"value\": %u, \"unit\": \"px\"}}}}",
                       spacing);
        emp_theme_t theme = {0};
        emp_theme_error_t error = {0};
        const emp_result_t good = emp_theme_parse(text, strlen(text), &theme, &error);
        const emp_result_t bad = emp_theme_parse(text, *number, &theme, &error);
        wrong += good != EMP_OK || theme.tokens.spacing != (float)spacing ? 1 : 0;
        wrong += bad != EMP_ERROR_BAD_FORMAT || error.column != *number + 1U ? 1 : 0;
    }
    return wrong;
}

int main(void)
{
    static unsigned int numbers[THREAD_COUNT] = {5, 100};
    SDL_Thread *threads[THREAD_COUNT] = {NULL};
    for (size_t i = 0; i < THREAD_COUNT; i++) {
        threads[i] = SDL_CreateThread(read_files, "reader", &numbers[i]);
        emp_check(threads[i] != NULL, "a thread starts");
    }
    for (size_t i = 0; i < THREAD_COUNT; i++) {
        int wrong = -1;
        SDL_WaitThread(threads[i], &wrong);
        emp_check(wrong == 0, "each thread gets its own results");
    }
    return emp_check_exit_code();
}
