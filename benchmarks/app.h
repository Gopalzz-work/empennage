/* One run of the benchmark app: it starts, opens a window, runs all cases with one version of the scene, and stops. */

#ifndef BENCHMARK_APP_H
#define BENCHMARK_APP_H

#include "scene.h"

#include <stdint.h>

/* Writes the results to stdout, one in each line: "sample <key> <value>" or "info <key> <text>". A process can run it one
 * time. start is the time of SDL_GetTicksNS at the start of main. Returns the exit code of the process. */
int benchmark_run_app(const scene_ui_t *ui, uint32_t frames, uint64_t start);

#endif
