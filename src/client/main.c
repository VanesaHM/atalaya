#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "client.h"
#include "procfs.h"

/* Tabla de órdenes (patrón Command), indexada por el modo elegido. */
static const ClientCommand COMMANDS[MODE_COUNT] = {
    [MODE_UI] = mode_ui,
    [MODE_ONCE] = mode_once,
    [MODE_BATCH] = mode_batch,
    [MODE_ALERT] = mode_alert,
};

/* main solo arma el contexto y delega en el modo elegido. */
int main(int argc, char *argv[])
{
    ClientOptions options;
    if (client_options_parse(argc, argv, &options) != 0) {
        return EXIT_FAILURE;
    }

    ClientContext context = {
        .sampler = {.read = procfs_read_snapshot,
                    .interval_ms = options.interval_ms,
                    .ticks_per_second = sysconf(_SC_CLK_TCK)},
        .socket_path = options.socket_path,
        .alert_pid = options.alert_pid,
    };
    char error[128];
    if (config_load(options.config_path, &context.limits, error, sizeof error) != 0) {
        fprintf(stderr, "atalaya: %s: %s\n", options.config_path, error);
        return EXIT_FAILURE;
    }
    return COMMANDS[options.mode](&context);
}
