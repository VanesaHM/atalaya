#include "alert_handler.h"

#include "alert_protocol.h"
#include "rules.h"

time_t alert_handler_monotonic_now(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec;
}

AlertStatus alert_handler_handle(const AlertHandler *handler, const void *buffer,
                                 size_t length, uid_t uid)
{
    AlertRequest request;
    if (alert_request_decode(buffer, length, &request) != ALERT_ACCEPTED) {
        return ALERT_INVALID;
    }
    /* Se revisa antes de medir: un pedido repetido no cuesta una medición. */
    if (rate_limiter_blocked(handler->limiter, uid, request.pid,
                             request.start_time, handler->now())) {
        return ALERT_RATE_LIMITED;
    }

    /* No se confía en el cliente: el demonio vuelve a medir. */
    ProcessInfo process;
    if (remeasure_process(&handler->remeasure, request.pid, request.start_time,
                          &process) != 0) {
        return ALERT_PROCESS_GONE;
    }
    const Rule *rule = rules_first_exceeded(&process, handler->limits);
    if (rule == NULL) {
        return ALERT_BELOW_THRESHOLD;
    }

    rate_limiter_record(handler->limiter, uid, request.pid, request.start_time,
                        handler->now());
    AlertEvent event = {.requester = uid, .process = process, .rule = rule->name};
    alert_publisher_notify(handler->publisher, &event);
    return ALERT_ACCEPTED;
}
