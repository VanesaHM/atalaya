#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "alert_handler.h"
#include "alert_protocol.h"

static const Thresholds LIMITS = {.cpu_percent = 80, .memory_kb = 500000,
                                  .required_samples = 3, .cooldown_seconds = 60};
static time_t clock_now = 100;
static unsigned long rss = 900000; /* supera la memoria */
static int notified;
static char last_line[256];

static time_t fake_now(void) { return clock_now; }

static int fake_reader(pid_t pid, ProcessInfo *out)
{
    if (pid != 7) {
        errno = ENOENT;
        return -1;
    }
    *out = (ProcessInfo){.pid = 7, .start_time = 42, .rss_kb = rss};
    snprintf(out->name, sizeof out->name, "evil\033name");
    return 0;
}

static void spy(const AlertSink *sink, const AlertEvent *event)
{
    (void)sink;
    notified++;
    alert_event_format(event, last_line, sizeof last_line);
}

static AlertStatus send(const AlertHandler *handler, int32_t pid,
                        unsigned long long start, uint32_t version)
{
    AlertRequest request = {.version = version, .pid = pid, .start_time = start};
    return alert_handler_handle(handler, &request, sizeof request, 1000);
}

int main(void)
{
    AlertSink sink = {.notify = spy};
    AlertPublisher publisher = {0};
    assert(alert_publisher_subscribe(&publisher, &sink) == 0);
    AlertHandler handler = {.limits = &LIMITS,
                            .remeasure = {fake_reader, 0, 100},
                            .limiter = rate_limiter_create(60),
                            .publisher = &publisher,
                            .now = fake_now};

    AlertRequest request = {.version = 1, .pid = 7};
    assert(alert_handler_handle(&handler, &request, 3, 1000) == ALERT_INVALID);
    assert(send(&handler, 7, 42, 99) == ALERT_INVALID);
    assert(send(&handler, -1, 42, 1) == ALERT_INVALID);
    assert(send(&handler, 8, 42, 1) == ALERT_PROCESS_GONE);
    assert(send(&handler, 7, 41, 1) == ALERT_PROCESS_GONE); /* PID reutilizado */

    assert(send(&handler, 7, 42, 1) == ALERT_ACCEPTED);
    assert(notified == 1);
    assert(strstr(last_line, "regla=memoria") && strstr(last_line, "evil?name"));
    assert(send(&handler, 7, 42, 1) == ALERT_RATE_LIMITED);

    clock_now += 60; /* termina la ventana del limitador */
    rss = 10;
    assert(send(&handler, 7, 42, 1) == ALERT_BELOW_THRESHOLD);
    assert(notified == 1);

    assert(strcmp(alert_status_text(ALERT_RATE_LIMITED),
                  "alerta repetida; espera antes de reenviar") == 0);
    rate_limiter_destroy(handler.limiter);
    puts("test_alert: OK");
    return 0;
}
