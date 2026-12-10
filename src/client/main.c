#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "config.h"
#include "procfs.h"
#include "sampler.h"
#include "view_table.h"

#define DEFAULT_CONFIG "/etc/atalaya.conf"

/* main solo arma las piezas: configuración, fuente, muestreo y vista. */
int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : DEFAULT_CONFIG;
    Thresholds limits = {0};
    char error[128];
    if (config_load(path, &limits, error, sizeof error) != 0) {
        fprintf(stderr, "atalaya: %s: %s\n", path, error);
        return EXIT_FAILURE;
    }

    Sampler sampler = {.read = procfs_read_snapshot,
                       .interval_seconds = 1,
                       .ticks_per_second = sysconf(_SC_CLK_TCK)};
    View view = view_table_create(stdout);
    Snapshot previous = {0};
    Snapshot current = {0};
    int status = EXIT_SUCCESS;

    if (sampler_take(&sampler, &previous, &current) == 0) {
        view.render(&view, &current, &limits);
    } else {
        perror("atalaya");
        status = EXIT_FAILURE;
    }
    snapshot_free(&previous);
    snapshot_free(&current);
    return status;
}
