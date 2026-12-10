#ifndef ATALAYA_CLIENT_H
#define ATALAYA_CLIENT_H

#include <sys/types.h>

#include "config.h"
#include "sampler.h"

typedef enum { MODE_UI = 0, MODE_ONCE, MODE_BATCH, MODE_ALERT, MODE_COUNT } ClientMode;

typedef struct {
    ClientMode mode;
    const char *config_path;
    const char *socket_path;
    unsigned interval_ms;
    pid_t alert_pid;
} ClientOptions;

/* Lo que comparte cualquier modo de ejecución. */
typedef struct {
    Thresholds limits;
    Sampler sampler;
    const char *socket_path;
    pid_t alert_pid;
} ClientContext;

/* Devuelve -1 e imprime la ayuda si los argumentos no son válidos. */
int client_options_parse(int argc, char *argv[], ClientOptions *out);

/*
 * Patrón Command: cada modo es una orden con la misma firma, elegida por
 * main desde una tabla. Agregar un modo no cambia a los demás.
 */
typedef int (*ClientCommand)(const ClientContext *context);

int mode_ui(const ClientContext *context);    /* interfaz ncurses */
int mode_once(const ClientContext *context);  /* una tabla y termina */
int mode_batch(const ClientContext *context); /* registra alertas sostenidas */
int mode_alert(const ClientContext *context); /* notifica un PID al demonio */

#endif
