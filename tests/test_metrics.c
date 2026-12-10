#include <assert.h>
#include <stdio.h>

#include "metrics.h"

int main(void)
{
    ProcessInfo before[] = {{.pid = 10, .start_time = 1, .cpu_ticks = 100},
                            {.pid = 20, .start_time = 1, .cpu_ticks = 500}};
    ProcessInfo after[] = {{.pid = 10, .start_time = 1, .cpu_ticks = 150},
                           /* PID reutilizado: es otro proceso. */
                           {.pid = 20, .start_time = 9, .cpu_ticks = 900}};
    Snapshot previous = {.items = before, .count = 2, .taken_at = {.tv_sec = 1}};
    Snapshot current = {.items = after, .count = 2, .taken_at = {.tv_sec = 2}};

    metrics_compute_cpu(&previous, &current, 100);

    assert(after[0].cpu_percent > 49.9 && after[0].cpu_percent < 50.1);
    assert(after[1].cpu_percent < 0.1);
    puts("test_metrics: OK");
    return 0;
}