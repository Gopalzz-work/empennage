/* The facts of the computer and of the process that SDL3 does not supply. No function returns the name of the computer or of
 * the user. */

#ifndef BENCHMARK_COMPUTER_H
#define BENCHMARK_COMPUTER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Prepares the clocks. On Windows it needs 0.1 s. Returns false if the system has no such clocks. */
bool computer_start_clocks(void);

/* The time that a CPU worked for this thread, and for all threads of the process, in nanoseconds. The time that the thread
 * waits is not included, also if a different process uses the CPU. */
uint64_t computer_thread_time(void);
uint64_t computer_process_time(void);

/* The memory that belongs only to this process, in bytes. Returns 0 if the system gives no value. */
uint64_t computer_private_memory(void);

/* Write a text, for example "AMD Ryzen 9 9950X" and "Windows, build 26100". Without a value, they write "unknown". */
void computer_cpu_name(char *text, size_t size);
void computer_system_name(char *text, size_t size);

#endif
