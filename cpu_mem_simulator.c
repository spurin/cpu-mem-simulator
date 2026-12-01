#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <signal.h>

#define MILLION 1000000

volatile sig_atomic_t keep_running = 1;

// Signal handler for SIGINT and SIGTERM
void handle_signal(int sig) {
    keep_running = 0;
}

// Microseconds of CPU time this process has used
static long long cpu_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return (long long)ts.tv_sec * MILLION + ts.tv_nsec / 1000;
}

// Microseconds of wall-clock time, from a clock that never jumps
static long long wall_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * MILLION + ts.tv_nsec / 1000;
}

// Function to simulate CPU load
// Each one-second cycle burns `millicores` milliseconds of CPU time, measured
// as CPU time rather than wall-clock time, then sleeps for whatever is left of
// the second. If a CPU limit throttles the process, the busy phase simply takes
// longer, so usage settles at the lower of `millicores` and the limit.
void simulate_cpu_load(int millicores) {
    long long active_time = (long long)millicores * 1000; // Microseconds of CPU time per cycle

    while (keep_running) {
        long long cycle_start = wall_time_us();
        long long cpu_start = cpu_time_us();

        // Busy-wait until this cycle's CPU time has actually been used
        while (keep_running && (cpu_time_us() - cpu_start) < active_time) {
        }

        // Sleep for the remainder of the second, if any is left
        long long elapsed = wall_time_us() - cycle_start;
        if (keep_running && elapsed < MILLION) usleep((useconds_t)(MILLION - elapsed));
    }
}

int main(int argc, char *argv[]) {
    int millicores = 0;  // Default to 0, meaning not set
    int memory_in_MiB = 0;  // Default to 0, meaning not set

    // Register signal handlers
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-millicores") == 0 && i + 1 < argc) {
            millicores = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-MiB") == 0 && i + 1 < argc) {
            memory_in_MiB = atoi(argv[++i]);
        } else {
            fprintf(stderr, "Unknown or incomplete argument: %s\n\n", argv[i]);
            fprintf(stderr, "Created by James Spurin @ DiveInto.\n\n");
            fprintf(stderr, "Usage: %s -millicores [value] -MiB [value]\n", argv[0]);
            fprintf(stderr, "Both arguments are optional but at least one must be provided.\n");
            return 1;
        }
    }

    if (millicores <= 0 && memory_in_MiB <= 0) {
        fprintf(stderr, "Created by James Spurin @ DiveInto.\n\n");
        fprintf(stderr, "No valid arguments provided. At least one parameter must be set.\n");
        fprintf(stderr, "Usage: %s -millicores [value] -MiB [value]\n", argv[0]);
        return 1;
    }

    if (millicores <= 0) {
        millicores = 100;  // Default millicore value if not specified
        printf("Defaulting millicores to 100 as none specified.\n");
    }

    if (memory_in_MiB <= 0) {
        memory_in_MiB = 10;  // Default memory value if not specified
        printf("Defaulting memory to 10 MiB as none specified.\n");
    }

    // Memory allocation
    char *memory = malloc(memory_in_MiB * 1024 * 1024);
    if (memory == NULL) {
        fprintf(stderr, "Failed to allocate memory.\n");
        return 1;
    }
    memset(memory, 0, memory_in_MiB * 1024 * 1024);

    printf("Simulating %d millicores and allocating %d MiB of memory indefinitely...\n", millicores, memory_in_MiB);
    simulate_cpu_load(millicores);

    // Free memory and exit cleanly
    free(memory);
    printf("Cleanly exiting after signal interruption.\n");
    return 0;
}
