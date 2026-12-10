#include "metrics.h"

static double elapsed_seconds(struct timespec from, struct timespec to)
{
    return (double)(to.tv_sec - from.tv_sec) +
           (double)(to.tv_nsec - from.tv_nsec) / 1e9;
}

/* Búsqueda lineal: suficiente para los cientos de procesos de un equipo. */
static const ProcessInfo *find_same_process(const Snapshot *snapshot,
                                            const ProcessInfo *target)
{
    for (size_t i = 0; i < snapshot->count; i++) {
        const ProcessInfo *candidate = &snapshot->items[i];
        if (candidate->pid == target->pid &&
            candidate->start_time == target->start_time) {
            return candidate;
        }
    }
    return NULL;
}

void metrics_compute_cpu(const Snapshot *previous, Snapshot *current,
                         long ticks_per_second)
{
    double elapsed = elapsed_seconds(previous->taken_at, current->taken_at);

    for (size_t i = 0; i < current->count; i++) {
        ProcessInfo *process = &current->items[i];
        const ProcessInfo *before = find_same_process(previous, process);

        process->cpu_percent = 0.0;
        if (before == NULL || elapsed <= 0.0 || ticks_per_second <= 0 ||
            process->cpu_ticks < before->cpu_ticks) {
            continue;
        }
        double used = (double)(process->cpu_ticks - before->cpu_ticks) /
                      (double)ticks_per_second;
        process->cpu_percent = 100.0 * used / elapsed;
    }
}