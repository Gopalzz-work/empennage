/* The report of the benchmark as text. */

#ifndef BENCHMARK_REPORT_H
#define BENCHMARK_REPORT_H

#include "results.h"

#include <stdio.h>

void report_write(FILE *file, const results_t *results);

/* Compares two results of the same computer. Returns the number of regressions of Empennage. */
size_t report_compare(FILE *file, const results_t *stored, const results_t *current);

#endif
