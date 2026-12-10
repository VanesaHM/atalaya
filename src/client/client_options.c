#include "client.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "alert.h"
#include "text.h"

#define MIN_INTERVAL_MS 100
#define MAX_INTERVAL_MS 59000 /* el RuleTracker pide muestrear cada < 60 s */

static void usage(const char *program)
{
    fprintf(stderr,
            "uso: %s [-1 | -b | -a PID] [-i segundos] [-s socket] [config]\n"
            "  (sin opciones)  interfaz interactiva\n"
            "  -1  imprime una tabla y termina\n"
            "  -b  modo registro: una línea por alerta sostenida\n"
            "  -a  notifica el PID al demonio y muestra la respuesta\n"
            "  -i  intervalo de muestreo, de 0.1 a 59 s (por defecto 1)\n"
            "  -s  socket del demonio (por defecto " ALERT_SOCKET_PATH ")\n"
            "  config  umbrales (por defecto /etc/atalaya.conf)\n",
            program);
}

static int parse_interval(const char *text, unsigned *out)
{
    char *end = NULL;
    double seconds = strtod(text, &end);
    double ms = seconds * 1000.0;
    if (end == text || *end != '\0' || ms < MIN_INTERVAL_MS || ms > MAX_INTERVAL_MS) {
        return -1;
    }
    *out = (unsigned)(ms + 0.5);
    return 0;
}

static int parse_option(int option, ClientOptions *out)
{
    unsigned long pid = 0;
    switch (option) {
    case '1': out->mode = MODE_ONCE; return 0;
    case 'b': out->mode = MODE_BATCH; return 0;
    case 's': out->socket_path = optarg; return 0;
    case 'i': return parse_interval(optarg, &out->interval_ms);
    case 'a':
        out->mode = MODE_ALERT;
        if (text_parse_positive(optarg, 0x7fffffffUL, &pid) != 0) {
            return -1;
        }
        out->alert_pid = (pid_t)pid;
        return 0;
    default: return -1;
    }
}

int client_options_parse(int argc, char *argv[], ClientOptions *out)
{
    *out = (ClientOptions){.mode = MODE_UI,
                           .config_path = "/etc/atalaya.conf",
                           .socket_path = ALERT_SOCKET_PATH,
                           .interval_ms = 1000};
    int option;
    while ((option = getopt(argc, argv, "1ba:i:s:")) != -1) {
        if (parse_option(option, out) != 0) {
            usage(argv[0]);
            return -1;
        }
    }
    if (argc - optind > 1) {
        usage(argv[0]);
        return -1;
    }
    if (optind < argc) {
        out->config_path = argv[optind];
    }
    return 0;
}
