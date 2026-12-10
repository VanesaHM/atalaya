#include "alert_sink.h"

#include <string.h>

#include "text.h"

int alert_publisher_subscribe(AlertPublisher *publisher, const AlertSink *sink)
{
    if (publisher->count == ALERT_MAX_SINKS) {
        return -1;
    }
    publisher->sinks[publisher->count++] = sink;
    return 0;
}

void alert_publisher_notify(const AlertPublisher *publisher,
                            const AlertEvent *event)
{
    for (size_t i = 0; i < publisher->count; i++) {
        publisher->sinks[i]->notify(publisher->sinks[i], event);
    }
}

int alert_event_format(const AlertEvent *event, char *buffer, size_t size)
{
    char name[PROCESS_NAME_MAX];
    snprintf(name, sizeof name, "%s", event->process.name);
    text_sanitize(name); /* el nombre lo elige el dueño del proceso */

    return snprintf(buffer, size,
                    "alerta: uid=%u notificó pid=%ld (%s) uid_proceso=%u "
                    "regla=%s cpu=%.1f%% rss=%lukB",
                    (unsigned)event->requester, (long)event->process.pid, name,
                    (unsigned)event->process.uid, event->rule,
                    event->process.cpu_percent, event->process.rss_kb);
}
