#ifndef ATALAYA_ENTRY_TABLE_H
#define ATALAYA_ENTRY_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#include "process.h"

/* Estado de alerta de un proceso, identificado por (pid, start_time). */
typedef struct {
    pid_t pid;
    unsigned long long start_time;
    unsigned streak;
    bool alerted;
    time_t last_alert;
    time_t last_seen;
} Entry;

typedef struct {
    Entry *entries;
    size_t count;
    size_t capacity;
} EntryTable;

Entry *entry_table_find(EntryTable *table, const ProcessInfo *process);

/* Reutiliza una entrada no vista en stale_after segundos o crea una nueva.
 * La devuelve inicializada para el proceso; NULL si no hay memoria. */
Entry *entry_table_claim(EntryTable *table, const ProcessInfo *process,
                         time_t now, time_t stale_after);

void entry_table_free(EntryTable *table);

#endif
