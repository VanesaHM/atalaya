#ifndef ATALAYA_SERVER_H
#define ATALAYA_SERVER_H

#include <signal.h>

#include "alert_handler.h"

/* Crea el socket de dominio Unix en path, accesible para todos los
 * usuarios (0666). Devuelve el descriptor o -1 con errno. */
int server_listen(const char *path);

/*
 * Atiende conexiones de una en una (un solo hilo) hasta que *stop sea
 * distinto de 0. Cada conexión: un AlertRequest, una respuesta int32_t.
 */
void server_run(int listen_fd, const AlertHandler *handler,
                volatile sig_atomic_t *stop);

#endif
