#include "snapshot.h"

#include <stdlib.h>

#include "grow.h"

#define INITIAL_CAPACITY 256

int snapshot_append(Snapshot *snapshot, const ProcessInfo *process)
{
    ProcessInfo *items = grow_if_full(snapshot->items, snapshot->count,
                                      &snapshot->capacity, sizeof *items,
                                      INITIAL_CAPACITY);
    if (items == NULL) {
        return -1;
    }
    snapshot->items = items;
    snapshot->items[snapshot->count++] = *process;
    return 0;
}

void snapshot_free(Snapshot *snapshot)
{
    free(snapshot->items);
    *snapshot = (Snapshot){0};
}
