#ifndef ATALAYA_SAMPLER_H
#define ATALAYA_SAMPLER_H

#include "process.h"

/* Fuente de procesos inyectable: procfs_read_snapshot en producción,
 * una fuente falsa en las pruebas (inversión de dependencias). */
typedef int (*SnapshotSource)(Snapshot *out);

typedef struct {
    SnapshotSource read;
    unsigned interval_seconds; /* espera entre las dos muestras */
    long ticks_per_second;     /* sysconf(_SC_CLK_TCK) */
} Sampler;

/* Toma dos muestras y deja el %CPU calculado en current.
 * Devuelve 0 si todo va bien; -1 con errno si falla. */
int sampler_take(const Sampler *sampler, Snapshot *previous, Snapshot *current);

#endif
