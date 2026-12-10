#ifndef ATALAYA_ALERT_CLIENT_H
#define ATALAYA_ALERT_CLIENT_H

#include <stdint.h>
#include <sys/types.h>

/*
 * Envía un AlertRequest al demonio y espera su respuesta.
 * Devuelve 0 y deja la respuesta en status; -1 con errno si el demonio
 * no está disponible (ENOENT, ECONNREFUSED) o no respondió a tiempo.
 */
int alert_client_send(const char *socket_path, pid_t pid,
                      unsigned long long start_time, int32_t *status);

#endif
