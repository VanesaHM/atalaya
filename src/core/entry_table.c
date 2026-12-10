#include "entry_table.h"

#include <stdlib.h>

#include "grow.h"

#define INITIAL_CAPACITY 16

Entry *entry_table_find(EntryTable *table, const ProcessInfo *process)
{
    for (size_t i = 0; i < table->count; i++) {
        Entry *entry = &table->entries[i];
        if (entry->pid == process->pid &&
            entry->start_time == process->start_time) {
            return entry;
        }
    }
    return NULL;
}

static Entry *find_stale(EntryTable *table, time_t now, time_t stale_after)
{
    for (size_t i = 0; i < table->count; i++) {
        if (now - table->entries[i].last_seen > stale_after) {
            return &table->entries[i];
        }
    }
    return NULL;
}

static Entry *append(EntryTable *table)
{
    Entry *entries = grow_if_full(table->entries, table->count,
                                  &table->capacity, sizeof *entries,
                                  INITIAL_CAPACITY);
    if (entries == NULL) {
        return NULL;
    }
    table->entries = entries;
    return &table->entries[table->count++];
}

Entry *entry_table_claim(EntryTable *table, const ProcessInfo *process,
                         time_t now, time_t stale_after)
{
    Entry *entry = find_stale(table, now, stale_after);
    if (entry == NULL) {
        entry = append(table);
    }
    if (entry != NULL) {
        *entry = (Entry){.pid = process->pid, .start_time = process->start_time,
                         .last_seen = now};
    }
    return entry;
}

void entry_table_free(EntryTable *table)
{
    free(table->entries);
    *table = (EntryTable){0};
}
