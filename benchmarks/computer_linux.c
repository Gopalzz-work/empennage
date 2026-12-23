#include "computer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint64_t read_clock(clockid_t clock)
{
    struct timespec time;
    return clock_gettime(clock, &time) == 0 ? (uint64_t)time.tv_sec * 1000000000U + (uint64_t)time.tv_nsec : 0U;
}

bool computer_start_clocks(void)
{
    return computer_thread_time() > 0U && computer_process_time() > 0U;
}

uint64_t computer_thread_time(void)
{
    return read_clock(CLOCK_THREAD_CPUTIME_ID);
}

uint64_t computer_process_time(void)
{
    return read_clock(CLOCK_PROCESS_CPUTIME_ID);
}

/* Copies the text after the prefix of the first line that starts with it, without the characters around it. */
static bool read_line(const char *path, const char *prefix, char *text, size_t size)
{
    enum { LINES_MAX = 1000 };
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }
    char line[512];
    bool found = false;
    for (int i = 0; i < LINES_MAX && !found && fgets(line, sizeof(line), file) != NULL; i++) {
        found = strncmp(line, prefix, strlen(prefix)) == 0;
    }
    (void)fclose(file); /* The program only read the file. */
    if (found) {
        const char *start = line + strlen(prefix);
        start += strspn(start, " \t:=\"");
        (void)snprintf(text, size, "%.*s", (int)strcspn(start, "\"\n"), start);
    }
    return found;
}

uint64_t computer_private_memory(void)
{
    char text[64];
    return read_line("/proc/self/status", "RssAnon", text, sizeof(text)) ? strtoull(text, NULL, 10) * 1024U : 0U;
}

void computer_cpu_name(char *text, size_t size)
{
    if (!read_line("/proc/cpuinfo", "model name", text, size)) {
        (void)snprintf(text, size, "unknown");
    }
}

void computer_system_name(char *text, size_t size)
{
    if (!read_line("/etc/os-release", "PRETTY_NAME", text, size)) {
        (void)snprintf(text, size, "unknown");
    }
}
