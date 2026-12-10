#include "procfs.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PATH_SIZE 64
#define FILE_SIZE 4096
#define INITIAL_CAPACITY 256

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

/* Extrae el UID real y la memoria residente. */
static int parse_status(const char *text, ProcessInfo *out)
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
    return parse_status(buffer, out);
}

static int snapshot_append(Snapshot *snapshot, const ProcessInfo *process)
{
    if (snapshot->count == snapshot->capacity) {
        size_t capacity = snapshot->capacity ? snapshot->capacity * 2
                                             : INITIAL_CAPACITY;
        ProcessInfo *items = realloc(snapshot->items, capacity * sizeof *items);
        if (items == NULL) {
            return -1;
        }
        snapshot->items = items;
        snapshot->capacity = capacity;
    }
    snapshot->items[snapshot->count++] = *process;
    return 0;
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

void snapshot_free(Snapshot *snapshot)
{
    free(snapshot->items);
    *snapshot = (Snapshot){0};
}