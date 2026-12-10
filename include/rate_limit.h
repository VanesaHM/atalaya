#ifndef ATALAYA_RATE_LIMIT_H
#define ATALAYA_RATE_LIMIT_H

#include <stdbool.h>
#include <sys/types.h>
#include <time.h>

/* Limita las alertas aceptadas por (usuario, proceso). Tipo opaco. */
typedef struct RateLimiter RateLimiter;

/* window_seconds: tiempo mínimo entre dos alertas del mismo par. */
RateLimiter *rate_limiter_create(unsigned window_seconds);

/* true si el usuario ya alertó ese proceso hace menos de la ventana. */
bool rate_limiter_blocked(RateLimiter *limiter, uid_t uid, pid_t pid,
                          unsigned long long start_time, time_t now);

/* Registra una alerta aceptada. Devuelve -1 si no hay memoria. */
int rate_limiter_record(RateLimiter *limiter, uid_t uid, pid_t pid,
                        unsigned long long start_time, time_t now);

void rate_limiter_destroy(RateLimiter *limiter);

#endif
