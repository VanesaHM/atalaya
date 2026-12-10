#ifndef ATALAYA_METRICS_H
#define ATALAYA_METRICS_H

#include "process.h"

void metrics_compute_cpu(const Snapshot *previous, Snapshot *current,
                         long ticks_per_second);

#endif