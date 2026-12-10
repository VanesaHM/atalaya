#include "snapshot.h"

#include <stdlib.h>

#define INITIAL_CAPACITY 256

int snapshot_append(Snapshot *snapshot, const ProcessInfo *process)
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

void snapshot_free(Snapshot *snapshot)
{
    free(snapshot->items);
    *snapshot = (Snapshot){0};
}
