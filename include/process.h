#ifndef ATALAYA_PROCESS_H
#define ATALAYA_PROCESS_H

#include <stddef.h>
#include <sys/types.h>
#include <time.h>

#define PROCESS_NAME_MAX 64

typedef struct {
    pid_t pid;
    uid_t uid;
    char name[PROCESS_NAME_MAX];
    char state;
    unsigned long long start_time; /* con el PID identifica al proceso */
    unsigned long long cpu_ticks;  /* utime + stime */
    double cpu_percent;
    unsigned long rss_kb;
} ProcessInfo;

typedef struct {
    ProcessInfo *items;
    size_t count;
    size_t capacity;
    struct timespec taken_at;      /* CLOCK_MONOTONIC */
} Snapshot;

#endif