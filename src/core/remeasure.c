#include "remeasure.h"

#include <errno.h>
#include <time.h>

#include "metrics.h"
#include "sampler.h"

/* Lee el proceso y le pone la hora: procfs_read_process no la asigna. */
static int read_one(const Remeasure *remeasure, pid_t pid,
                    unsigned long long start_time, ProcessInfo *process,
                    struct timespec *taken_at)
{
    if (remeasure->read(pid, process) != 0 || process->start_time != start_time) {
        errno = ESRCH;
        return -1;
    }
    return clock_gettime(CLOCK_MONOTONIC, taken_at);
}

int remeasure_process(const Remeasure *remeasure, pid_t pid,
                      unsigned long long start_time, ProcessInfo *out)
{
    ProcessInfo before;
    ProcessInfo after;
    Snapshot previous = {.items = &before, .count = 1, .capacity = 1};
    Snapshot current = {.items = &after, .count = 1, .capacity = 1};

    if (read_one(remeasure, pid, start_time, &before, &previous.taken_at) != 0) {
        return -1;
    }
    sampler_sleep_ms(remeasure->interval_ms);
    if (read_one(remeasure, pid, start_time, &after, &current.taken_at) != 0) {
        return -1;
    }
    metrics_compute_cpu(&previous, &current, remeasure->ticks_per_second);
    *out = after;
    return 0;
}
