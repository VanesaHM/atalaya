#ifndef ATALAYA_REMEASURE_H
#define ATALAYA_REMEASURE_H

#include "process.h"

/* Lector inyectable: procfs_read_process en producción, falso en pruebas. */
typedef int (*ProcessReader)(pid_t pid, ProcessInfo *out);

typedef struct {
    ProcessReader read;
    unsigned interval_ms;
    long ticks_per_second;
} Remeasure;

/*
 * Mide de nuevo un proceso con dos lecturas separadas por interval_ms.
 * Devuelve 0 y deja el %CPU en out. Devuelve -1 con errno = ESRCH si el
 * proceso terminó o si su start_time no coincide (PID reutilizado).
 */
int remeasure_process(const Remeasure *remeasure, pid_t pid,
                      unsigned long long start_time, ProcessInfo *out);

#endif
