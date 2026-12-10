#include "alert_sink.h"

#include <syslog.h>
#include <time.h>

#define LINE_SIZE 256

static void notify_syslog(const AlertSink *sink, const AlertEvent *event)
{
    (void)sink;
    char line[LINE_SIZE];
    alert_event_format(event, line, sizeof line);
    syslog(LOG_WARNING, "%s", line);
}

static void notify_file(const AlertSink *sink, const AlertEvent *event)
{
    FILE *stream = sink->context;
    char line[LINE_SIZE];
    char stamp[32];
    time_t now = time(NULL);
    struct tm local;

    alert_event_format(event, line, sizeof line);
    strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", localtime_r(&now, &local));
    fprintf(stream, "%s %s\n", stamp, line);
    fflush(stream); /* la alerta queda en disco aunque el demonio muera */
}

AlertSink alert_sink_syslog(void)
{
    return (AlertSink){.notify = notify_syslog, .context = NULL};
}

AlertSink alert_sink_file(FILE *stream)
{
    return (AlertSink){.notify = notify_file, .context = stream};
}
