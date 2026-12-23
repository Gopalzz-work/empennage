#include "cpu_time.h"

#include <empennage/testkit.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

uint64_t emp_test_cpu_time(void)
{
#if defined(_WIN32)
    /* clock() of Windows is not the CPU time. */
    FILETIME created;
    FILETIME ended;
    FILETIME kernel;
    FILETIME user;
    emp_check(GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user) != 0, "the CPU time is known");
    const uint64_t kernel_time = (uint64_t)kernel.dwHighDateTime << 32U | kernel.dwLowDateTime;
    const uint64_t user_time = (uint64_t)user.dwHighDateTime << 32U | user.dwLowDateTime;
    return (kernel_time + user_time) / 10000U; /* The unit is 100 ns. */
#else
    const clock_t time = clock();
    emp_check(time != (clock_t)-1, "the CPU time is known");
    return (uint64_t)time * 1000U / (uint64_t)CLOCKS_PER_SEC;
#endif
}
