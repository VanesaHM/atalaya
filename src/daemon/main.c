#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>

#include "alert_handler.h"
#include "daemon_options.h"
#include "privileges.h"
#include "procfs.h"
#include "server.h"
#include "stop_signal.h"

#define REMEASURE_MS 500

static volatile sig_atomic_t stop;

/* Arma el manejador con sus dependencias reales y atiende hasta SIGTERM. */
static int serve(const DaemonOptions *options, const Thresholds *limits,
                 FILE *log)
{
    AlertSink syslog_sink = alert_sink_syslog();
    AlertSink file_sink = alert_sink_file(log);
    AlertPublisher publisher = {0};
    alert_publisher_subscribe(&publisher, &syslog_sink);
    alert_publisher_subscribe(&publisher, &file_sink);

    RateLimiter *limiter = rate_limiter_create(limits->cooldown_seconds);
    int fd = limiter ? server_listen(options->socket_path) : -1;
    if (fd < 0) {
        fprintf(stderr, "atalayad: %s: %s\n", options->socket_path, strerror(errno));
        rate_limiter_destroy(limiter);
        return EXIT_FAILURE;
    }
    AlertHandler handler = {
        .limits = limits,
        .remeasure = {procfs_read_process, REMEASURE_MS, sysconf(_SC_CLK_TCK)},
        .limiter = limiter,
        .publisher = &publisher,
        .now = alert_handler_monotonic_now,
    };
    syslog(LOG_INFO, "escuchando en %s", options->socket_path);
    server_run(fd, &handler, &stop);

    syslog(LOG_INFO, "detenido");
    close(fd);
    unlink(options->socket_path);
    rate_limiter_destroy(limiter);
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    DaemonOptions options;
    Thresholds limits;
    char error[160];
    if (daemon_options_parse(argc, argv, &options) != 0) {
        return EXIT_FAILURE;
    }
    if (config_load(options.config_path, &limits, error, sizeof error) != 0) {
        fprintf(stderr, "atalayad: %s: %s\n", options.config_path, error);
        return EXIT_FAILURE;
    }
    /* El registro se abre antes de soltar root: luego ya no se podría. */
    FILE *log = fopen(options.log_path, "a");
    if (log == NULL) {
        fprintf(stderr, "atalayad: %s: %s\n", options.log_path, strerror(errno));
        return EXIT_FAILURE;
    }
    if (privileges_drop(options.user, ALERT_RUNTIME_DIR, error, sizeof error) != 0) {
        fprintf(stderr, "atalayad: %s\n", error);
        fclose(log);
        return EXIT_FAILURE;
    }
    stop_signal_install(&stop);
    openlog("atalayad", LOG_PID, LOG_DAEMON);
    int status = serve(&options, &limits, log);
    closelog();
    fclose(log);
    return status;
}
