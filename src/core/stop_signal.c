#include "stop_signal.h"

#include <stddef.h>

static volatile sig_atomic_t *stop_flag;

static void request_stop(int signal_number)
{
    (void)signal_number;
    *stop_flag = 1;
}

int stop_signal_install(volatile sig_atomic_t *stop)
{
    stop_flag = stop;
    struct sigaction action = {.sa_handler = request_stop};
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) != 0 ||
        sigaction(SIGINT, &action, NULL) != 0) {
        return -1;
    }
    signal(SIGPIPE, SIG_IGN);
    return 0;
}
