#include "daemon_options.h"

#include <stdio.h>
#include <unistd.h>

#include "alert.h"

static void usage(const char *program)
{
    fprintf(stderr,
            "uso: %s [-c config] [-l registro] [-s socket] [-u usuario]\n"
            "  -c  umbrales (por defecto /etc/atalaya.conf)\n"
            "  -l  archivo de alertas (por defecto /var/log/atalaya.log)\n"
            "  -s  socket (por defecto " ALERT_SOCKET_PATH ")\n"
            "  -u  usuario sin privilegios si arranca como root (atalaya)\n",
            program);
}

int daemon_options_parse(int argc, char *argv[], DaemonOptions *out)
{
    *out = (DaemonOptions){
        .config_path = "/etc/atalaya.conf",
        .log_path = "/var/log/atalaya.log",
        .socket_path = ALERT_SOCKET_PATH,
        .user = "atalaya",
    };
    int option;
    while ((option = getopt(argc, argv, "c:l:s:u:")) != -1) {
        switch (option) {
        case 'c': out->config_path = optarg; break;
        case 'l': out->log_path = optarg; break;
        case 's': out->socket_path = optarg; break;
        case 'u': out->user = optarg; break;
        default: usage(argv[0]); return -1;
        }
    }
    if (optind != argc) {
        usage(argv[0]);
        return -1;
    }
    return 0;
}
