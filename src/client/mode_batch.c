#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "client.h"
#include "rules.h"
#include "snapshot.h"
#include "stop_signal.h"
#include "text.h"
#include "tracker.h"

static volatile sig_atomic_t stop;

static double wall_seconds(void)
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}

/* Una línea por alerta sostenida; la hora real permite medir la demora
 * de detección en los experimentos. */
static void report(RuleTracker *tracker, const Snapshot *snapshot,
                   const Thresholds *limits)
{
    for (size_t i = 0; i < snapshot->count; i++) {
        const ProcessInfo *p = &snapshot->items[i];
        if (!rules_tracker_should_alert(tracker, p, snapshot->taken_at.tv_sec)) {
            continue;
        }
        char name[PROCESS_NAME_MAX];
        snprintf(name, sizeof name, "%s", p->name);
        text_sanitize(name);
        printf("%.3f ALERTA pid=%ld nombre=%s regla=%s cpu=%.1f rss=%lu\n",
               wall_seconds(), (long)p->pid, name,
               rules_first_exceeded(p, limits)->name, p->cpu_percent, p->rss_kb);
    }
    fflush(stdout);
}

int mode_batch(const ClientContext *context)
{
    RuleTracker *tracker = rules_tracker_create(&context->limits);
    Snapshot previous = {0};
    Snapshot current = {0};
    int status = EXIT_SUCCESS;

    stop_signal_install(&stop);
    if (tracker == NULL || context->sampler.read(&current) != 0) {
        perror("atalaya");
        status = EXIT_FAILURE;
    }
    printf("%.3f INICIO intervalo_ms=%u\n", wall_seconds(),
           context->sampler.interval_ms);
    while (status == EXIT_SUCCESS && !stop) {
        sampler_sleep_ms(context->sampler.interval_ms);
        if (stop) {
            break;
        }
        if (sampler_refresh(&context->sampler, &previous, &current) != 0) {
            perror("atalaya");
            status = EXIT_FAILURE;
            break;
        }
        report(tracker, &current, &context->limits);
    }
    rules_tracker_destroy(tracker);
    snapshot_free(&previous);
    snapshot_free(&current);
    return status;
}
