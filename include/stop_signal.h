#ifndef ATALAYA_STOP_SIGNAL_H
#define ATALAYA_STOP_SIGNAL_H

#include <signal.h>

/* SIGTERM y SIGINT ponen *stop en 1 sin SA_RESTART, así poll() vuelve
 * con EINTR y el bucle principal termina limpiamente. Ignora SIGPIPE. */
int stop_signal_install(volatile sig_atomic_t *stop);

#endif
