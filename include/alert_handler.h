#ifndef ATALAYA_ALERT_HANDLER_H
#define ATALAYA_ALERT_HANDLER_H

#include <stddef.h>
#include <sys/types.h>
#include <time.h>

#include "alert.h"
#include "alert_sink.h"
#include "config.h"
#include "rate_limit.h"
#include "remeasure.h"

/* Dependencias inyectadas: el manejador no sabe de sockets ni de /proc,
 * así que se prueba con lectores y relojes falsos. */
typedef struct {
    const Thresholds *limits;
    Remeasure remeasure;
    RateLimiter *limiter;
    const AlertPublisher *publisher;
    time_t (*now)(void); /* segundos de CLOCK_MONOTONIC */
} AlertHandler;

/* Procesa un mensaje crudo de uid y devuelve la respuesta a enviar. */
AlertStatus alert_handler_handle(const AlertHandler *handler, const void *buffer,
                                 size_t length, uid_t uid);

/* Reloj real para producción. */
time_t alert_handler_monotonic_now(void);

#endif
