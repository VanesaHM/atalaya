#include <stdio.h>
#include <stdlib.h>

#include "procfs.h"

int main(void)
{
    Snapshot snapshot = {0};
    if (procfs_read_snapshot(&snapshot) != 0) {
        perror("atalaya");
        snapshot_free(&snapshot);
        return EXIT_FAILURE;
    }
    printf("%7s %6s %2s %10s %s\n", "PID", "UID", "S", "RSS(kB)", "NOMBRE");
    for (size_t i = 0; i < snapshot.count; i++) {
        const ProcessInfo *p = &snapshot.items[i];
        printf("%7ld %6u %2c %10lu %s\n", (long)p->pid, (unsigned)p->uid,
               p->state, p->rss_kb, p->name);
    }
    printf("%zu procesos\n", snapshot.count);
    snapshot_free(&snapshot);
    return EXIT_SUCCESS;
}