#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "metrics.h"
#include "procfs.h"

static void print_snapshot(const Snapshot *snapshot)
{
    printf("%7s %6s %2s %6s %10s %s\n",
           "PID", "UID", "S", "CPU%", "RSS(kB)", "NOMBRE");
    for (size_t i = 0; i < snapshot->count; i++) {
        const ProcessInfo *p = &snapshot->items[i];
        printf("%7ld %6u %2c %6.1f %10lu %s\n", (long)p->pid, (unsigned)p->uid,
               p->state, p->cpu_percent, p->rss_kb, p->name);
    }
}

int main(void)
{
    Snapshot previous = {0};
    Snapshot current = {0};
    int status = EXIT_FAILURE;

    /* El %CPU necesita dos muestras separadas en el tiempo. */
    if (procfs_read_snapshot(&previous) == 0 && sleep(1) == 0 &&
        procfs_read_snapshot(&current) == 0) {
        metrics_compute_cpu(&previous, &current, sysconf(_SC_CLK_TCK));
        print_snapshot(&current);
        status = EXIT_SUCCESS;
    } else {
        perror("atalaya");
    }
    snapshot_free(&previous);
    snapshot_free(&current);
    return status;
}