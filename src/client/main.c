#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "config.h"
#include "metrics.h"
#include "procfs.h"
#include "rules.h"
#include "snapshot.h"

#define DEFAULT_CONFIG "/etc/atalaya.conf"

static void print_snapshot(const Snapshot *snapshot, const Thresholds *limits)
{
    printf("  %7s %6s %2s %6s %10s %s\n",
           "PID", "UID", "S", "CPU%", "RSS(kB)", "NOMBRE");
    for (size_t i = 0; i < snapshot->count; i++) {
        const ProcessInfo *p = &snapshot->items[i];
        printf("%c %7ld %6u %2c %6.1f %10lu %s\n",
               rules_exceeds(p, limits) ? '!' : ' ', (long)p->pid,
               (unsigned)p->uid, p->state, p->cpu_percent, p->rss_kb, p->name);
    }
}

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : DEFAULT_CONFIG;
    Thresholds limits = {0};
    char error[128];
    if (config_load(path, &limits, error, sizeof error) != 0) {
        fprintf(stderr, "atalaya: %s: %s\n", path, error);
        return EXIT_FAILURE;
    }

    Snapshot previous = {0};
    Snapshot current = {0};
    int status = EXIT_FAILURE;

    /* El %CPU necesita dos muestras separadas en el tiempo. */
    if (procfs_read_snapshot(&previous) == 0 && sleep(1) == 0 &&
        procfs_read_snapshot(&current) == 0) {
        metrics_compute_cpu(&previous, &current, sysconf(_SC_CLK_TCK));
        print_snapshot(&current, &limits);
        status = EXIT_SUCCESS;
    } else {
        perror("atalaya");
    }
    snapshot_free(&previous);
    snapshot_free(&current);
    return status;
}