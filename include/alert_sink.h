#ifndef ATALAYA_ALERT_SINK_H
#define ATALAYA_ALERT_SINK_H

#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>

#include "process.h"

/* Lo que se registra cuando el demonio acepta una alerta. */
typedef struct {
    uid_t requester;      /* UID de quien notificó (SO_PEERCRED) */
    ProcessInfo process;  /* medición hecha por el demonio */
    const char *rule;     /* regla superada: "cpu" o "memoria" */
} AlertEvent;

/*
 * Patrón Observer: cada destino (syslog, archivo, ...) se suscribe al
 * publicador y recibe cada alerta aceptada. Agregar un destino nuevo no
 * cambia al manejador que publica.
 */
typedef struct AlertSink AlertSink;
struct AlertSink {
    void (*notify)(const AlertSink *sink, const AlertEvent *event);
    void *context;
};

#define ALERT_MAX_SINKS 4

typedef struct {
    const AlertSink *sinks[ALERT_MAX_SINKS];
    size_t count;
} AlertPublisher;

/* Devuelve -1 si ya no hay lugar para otro destino. */
int alert_publisher_subscribe(AlertPublisher *publisher, const AlertSink *sink);
void alert_publisher_notify(const AlertPublisher *publisher,
                            const AlertEvent *event);

/* Destinos concretos. */
AlertSink alert_sink_syslog(void);
AlertSink alert_sink_file(FILE *stream);

/* Escribe la línea de registro de un evento (compartido por los destinos). */
int alert_event_format(const AlertEvent *event, char *buffer, size_t size);

#endif
