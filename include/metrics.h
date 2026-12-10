#ifndef ATALAYA_METRICS_H
#define ATALAYA_METRICS_H

#include "process.h"

/* Calcula cpu_percent en current comparándolo con previous.
 * Los procesos nuevos quedan en 0. 100 equivale a un núcleo. */
void metrics_compute_cpu(const Snapshot *previous, Snapshot *current,
                         long ticks_per_second);

#endif