#ifndef ATALAYA_DAEMON_OPTIONS_H
#define ATALAYA_DAEMON_OPTIONS_H

typedef struct {
    const char *config_path;
    const char *log_path;
    const char *socket_path;
    const char *user;
} DaemonOptions;

/* Lee -c config -l registro -s socket -u usuario. Devuelve -1 e imprime
 * la ayuda si los argumentos no son válidos. */
int daemon_options_parse(int argc, char *argv[], DaemonOptions *out);

#endif
