#include "procfs.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

/* Funciones puras: solo interpretan texto, no tocan el sistema. */

int procfs_parse_stat(const char *text, ProcessInfo *out)
{
    /* El nombre puede contener espacios y paréntesis. */
    const char *open = strchr(text, '(');
    const char *close = strrchr(text, ')');
    if (open == NULL || close == NULL || close < open) {
        errno = EINVAL;
        return -1;
    }
    int length = (int)(close - open - 1);
    snprintf(out->name, sizeof out->name, "%.*s", length, open + 1);

    unsigned long long utime = 0;
    unsigned long long stime = 0;
    /* Campos 3 (estado), 14, 15 y 22; los %* se descartan. */
    int fields = sscanf(close + 1,
                        " %c %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s"
                        " %llu %llu %*s %*s %*s %*s %*s %*s %llu",
                        &out->state, &utime, &stime, &out->start_time);
    if (fields != 4) {
        errno = EINVAL;
        return -1;
    }
    out->cpu_ticks = utime + stime;
    return 0;
}

int procfs_parse_status(const char *text, ProcessInfo *out)
{
    const char *uid_line = strstr(text, "\nUid:");
    unsigned int uid = 0;
    if (uid_line == NULL || sscanf(uid_line, "\nUid: %u", &uid) != 1) {
        errno = EINVAL;
        return -1;
    }
    out->uid = (uid_t)uid;

    /* Los hilos del kernel y los zombis no tienen VmRSS. */
    const char *rss_line = strstr(text, "\nVmRSS:");
    if (rss_line != NULL && sscanf(rss_line, "\nVmRSS: %lu", &out->rss_kb) != 1) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}
