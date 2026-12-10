#include "sampler.h"

#include <errno.h>
#include <time.h>

#include "metrics.h"

void sampler_sleep_ms(unsigned ms)
{
    struct timespec rest = {.tv_sec = ms / 1000,
                            .tv_nsec = (long)(ms % 1000) * 1000000L};
    while (nanosleep(&rest, &rest) != 0 && errno == EINTR) {
    }
}

int sampler_take(const Sampler *sampler, Snapshot *previous, Snapshot *current)
{
    /* El %CPU necesita dos muestras separadas en el tiempo. */
    if (sampler->read(previous) != 0) {
        return -1;
    }
    sampler_sleep_ms(sampler->interval_ms);
    if (sampler->read(current) != 0) {
        return -1;
    }
    metrics_compute_cpu(previous, current, sampler->ticks_per_second);
    return 0;
}

int sampler_refresh(const Sampler *sampler, Snapshot *previous, Snapshot *current)
{
    Snapshot older = *previous;
    *previous = *current;
    *current = older; /* reutiliza la memoria de la muestra más vieja */
    if (sampler->read(current) != 0) {
        return -1;
    }
    metrics_compute_cpu(previous, current, sampler->ticks_per_second);
    return 0;
}
