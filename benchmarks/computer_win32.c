#include "computer.h"

#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <psapi.h>

/* Windows counts the CPU time of a thread in cycles of a clock with a constant frequency. Its other counters have steps of
 * 16 ms. */
static double cycles_per_nanosecond;

static uint64_t thread_cycles(void)
{
    ULONG64 cycles = 0;
    return QueryThreadCycleTime(GetCurrentThread(), &cycles) ? (uint64_t)cycles : 0U;
}

/* Compares the two clocks. If a different process interrupts this thread, the result is too small. */
static double measure_frequency(double counts_per_nanosecond)
{
    enum { READS_MAX = 100000000 };
    const double period = 5e6; /* nanoseconds */
    LARGE_INTEGER start;
    LARGE_INTEGER end;
    (void)QueryPerformanceCounter(&start); /* It cannot fail since Windows XP. */
    const uint64_t cycles = thread_cycles();
    double time = 0.0;
    for (int i = 0; i < READS_MAX && time < period; i++) {
        (void)QueryPerformanceCounter(&end);
        time = (double)(end.QuadPart - start.QuadPart) / counts_per_nanosecond;
    }
    return time > 0.0 ? (double)(thread_cycles() - cycles) / time : 0.0;
}

/* Windows can run a process slower if its window does not have the focus. The benchmark does not take the focus. */
static void request_full_speed(void)
{
    PROCESS_POWER_THROTTLING_STATE state = {
        .Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION,
        .ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED,
        .StateMask = 0,
    };
    /* An older Windows does not have this function, and it also does not make the process slower. */
    (void)SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state));
}

bool computer_start_clocks(void)
{
    enum { TRIES = 20 };
    request_full_speed();
    LARGE_INTEGER frequency;
    (void)QueryPerformanceFrequency(&frequency);
    for (int i = 0; i < TRIES; i++) {
        const double result = measure_frequency((double)frequency.QuadPart / 1e9);
        cycles_per_nanosecond = result > cycles_per_nanosecond ? result : cycles_per_nanosecond;
    }
    return cycles_per_nanosecond > 0.0;
}

uint64_t computer_thread_time(void)
{
    return (uint64_t)((double)thread_cycles() / cycles_per_nanosecond);
}

uint64_t computer_process_time(void)
{
    ULONG64 cycles = 0;
    return QueryProcessCycleTime(GetCurrentProcess(), &cycles) ? (uint64_t)((double)cycles / cycles_per_nanosecond) : 0U;
}

uint64_t computer_private_memory(void)
{
    PROCESS_MEMORY_COUNTERS_EX counters = {.cb = sizeof(counters)};
    return GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&counters, sizeof(counters))
               ? (uint64_t)counters.PrivateUsage
               : 0U;
}

static bool read_registry(const char *key, const char *name, char *text, size_t size)
{
    DWORD length = (DWORD)size;
    return RegGetValueA(HKEY_LOCAL_MACHINE, key, name, RRF_RT_REG_SZ, NULL, text, &length) == ERROR_SUCCESS;
}

void computer_cpu_name(char *text, size_t size)
{
    if (!read_registry("HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", text, size)) {
        (void)snprintf(text, size, "unknown");
    }
    for (size_t length = strlen(text); length > 0U && text[length - 1U] == ' '; length--) {
        text[length - 1U] = '\0'; /* Some CPUs have spaces after their name. */
    }
}

void computer_system_name(char *text, size_t size)
{
    char build[16];
    const bool found =
        read_registry("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "CurrentBuildNumber", build, sizeof(build));
    (void)snprintf(text, size, "Windows, build %s", found ? build : "unknown");
}
