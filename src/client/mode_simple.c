#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alert_client.h"
#include "alert_protocol.h"
#include "client.h"
#include "procfs.h"
#include "sort.h"
#include "view_table.h"

int mode_once(const ClientContext *context)
{
    Snapshot previous = {0};
    Snapshot current = {0};
    int status = EXIT_SUCCESS;

    if (sampler_take(&context->sampler, &previous, &current) == 0) {
        snapshot_sort(&current, SORT_BY_CPU);
        View view = view_table_create(stdout);
        view.render(&view, &current, &context->limits);
    } else {
        perror("atalaya");
        status = EXIT_FAILURE;
    }
    snapshot_free(&previous);
    snapshot_free(&current);
    return status;
}

/* Sale con 0 solo si el demonio aceptó la alerta (útil en scripts). */
int mode_alert(const ClientContext *context)
{
    ProcessInfo process;
    if (procfs_read_process(context->alert_pid, &process) != 0) {
        fprintf(stderr, "atalaya: PID %ld: %s\n", (long)context->alert_pid,
                strerror(errno));
        return EXIT_FAILURE;
    }
    int32_t status = 0;
    if (alert_client_send(context->socket_path, process.pid, process.start_time,
                          &status) != 0) {
        fprintf(stderr, "atalaya: demonio no disponible (%s): %s\n",
                context->socket_path, strerror(errno));
        return EXIT_FAILURE;
    }
    printf("PID %ld: %s\n", (long)process.pid, alert_status_text(status));
    return status == ALERT_ACCEPTED ? EXIT_SUCCESS : EXIT_FAILURE;
}
