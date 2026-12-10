#include "procfs.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define PATH_SIZE 64
#define FILE_SIZE 4096

/* Lee /proc/<pid>/<file> como texto terminado en '\0'. */
static int read_proc_file(pid_t pid, const char *file, char *buffer, size_t size)
{
    char path[PATH_SIZE];
    snprintf(path, sizeof path, "/proc/%ld/%s", (long)pid, file);

    FILE *stream = fopen(path, "r");
    if (stream == NULL) {
        return -1;
    }
    size_t length = fread(buffer, 1, size - 1, stream);
    int error = ferror(stream) ? errno : 0;
    fclose(stream);

    if (error != 0) {
        errno = error;
        return -1;
    }
    buffer[length] = '\0';
    return 0;
}

int procfs_read_process(pid_t pid, ProcessInfo *out)
{
    char buffer[FILE_SIZE];
    *out = (ProcessInfo){.pid = pid};

    if (read_proc_file(pid, "stat", buffer, sizeof buffer) != 0 ||
        procfs_parse_stat(buffer, out) != 0) {
        return -1;
    }
    if (read_proc_file(pid, "status", buffer, sizeof buffer) != 0) {
        return -1;
    }
    return procfs_parse_status(buffer, out);
}

int procfs_read_snapshot(Snapshot *out)
{
    if (clock_gettime(CLOCK_MONOTONIC, &out->taken_at) != 0) {
        return -1;
    }
    DIR *directory = opendir("/proc");
    if (directory == NULL) {
        return -1;
    }
    out->count = 0;

    int result = 0;
    const struct dirent *entry;
    while (result == 0 && (entry = readdir(directory)) != NULL) {
        if (!isdigit((unsigned char)entry->d_name[0])) {
            continue;
        }
        ProcessInfo process;
        pid_t pid = (pid_t)strtol(entry->d_name, NULL, 10);
        /* Un proceso que termina o no se puede leer se omite. */
        if (procfs_read_process(pid, &process) == 0) {
            result = snapshot_append(out, &process);
        }
    }
    closedir(directory);
    return result;
}
