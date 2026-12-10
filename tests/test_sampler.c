#include <assert.h>
#include <stdio.h>

#include "sampler.h"
#include "snapshot.h"

static int calls;

/* Fuente falsa: el mismo proceso gana 50 ticks en 1 segundo. */
static int fake_source(Snapshot *out)
{
    ProcessInfo process = {.pid = 7, .start_time = 1,
                           .cpu_ticks = 100 + 50 * (unsigned)calls};
    out->count = 0;
    out->taken_at = (struct timespec){.tv_sec = 10 + calls};
    calls++;
    return snapshot_append(out, &process);
}

static int failing_source(Snapshot *out)
{
    (void)out;
    return -1;
}

int main(void)
{
    Sampler sampler = {.read = fake_source, .ticks_per_second = 100};
    Snapshot previous = {0};
    Snapshot current = {0};

    assert(sampler_take(&sampler, &previous, &current) == 0);
    assert(calls == 2);
    assert(current.items[0].cpu_percent > 49.9 &&
           current.items[0].cpu_percent < 50.1);

    /* Refresco continuo: la muestra actual pasa a ser la anterior. */
    assert(sampler_refresh(&sampler, &previous, &current) == 0);
    assert(calls == 3);
    assert(previous.items[0].cpu_ticks == 150);
    assert(current.items[0].cpu_ticks == 200);
    assert(current.items[0].cpu_percent > 49.9);

    sampler.read = failing_source;
    assert(sampler_take(&sampler, &previous, &current) == -1);

    snapshot_free(&previous);
    snapshot_free(&current);
    puts("test_sampler: OK");
    return 0;
}
