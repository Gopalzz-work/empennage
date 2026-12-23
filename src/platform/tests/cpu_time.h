/* The CPU time of a test program. */

#ifndef EMP_TEST_CPU_TIME_H
#define EMP_TEST_CPU_TIME_H

#include <stdint.h>

/* Returns the CPU time of all threads of this program in milliseconds. Windows counts in units of 16 ms. */
uint64_t emp_test_cpu_time(void);

#endif
