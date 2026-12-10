#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "remeasure.h"

static int reads;

/* Proceso falso que consume 1 tick por lectura con start_time 42. */
static int fake_reader(pid_t pid, ProcessInfo *out)
{
    if (pid != 7) {
        errno = ENOENT;
        return -1;
    }
    *out = (ProcessInfo){.pid = pid, .start_time = 42,
                         .cpu_ticks = (unsigned long long)reads++,
                         .rss_kb = 1000};
    return 0;
}

int main(void)
{
    Remeasure remeasure = {.read = fake_reader, .interval_ms = 10,
                           .ticks_per_second = 100};
    ProcessInfo process;

    assert(remeasure_process(&remeasure, 7, 42, &process) == 0);
    assert(reads == 2);
    assert(process.rss_kb == 1000 && process.cpu_percent > 0.0);

    /* PID reutilizado: otro start_time significa otro proceso. */
    assert(remeasure_process(&remeasure, 7, 41, &process) == -1);
    assert(errno == ESRCH);

    assert(remeasure_process(&remeasure, 8, 42, &process) == -1);
    assert(errno == ESRCH);
    puts("test_remeasure: OK");
    return 0;
}
