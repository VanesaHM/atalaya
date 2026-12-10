#include "sampler.h"

#include <unistd.h>

#include "metrics.h"

int sampler_take(const Sampler *sampler, Snapshot *previous, Snapshot *current)
{
    /* El %CPU necesita dos muestras separadas en el tiempo. */
    if (sampler->read(previous) != 0) {
        return -1;
    }
    sleep(sampler->interval_seconds);
    if (sampler->read(current) != 0) {
        return -1;
    }
    metrics_compute_cpu(previous, current, sampler->ticks_per_second);
    return 0;
}
