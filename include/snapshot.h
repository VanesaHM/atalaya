#ifndef ATALAYA_SNAPSHOT_H
#define ATALAYA_SNAPSHOT_H

#include "process.h"

/* Agrega una copia del proceso; crece al doble si hace falta. */
int snapshot_append(Snapshot *snapshot, const ProcessInfo *process);

/* Libera la memoria y deja el Snapshot en {0}. */
void snapshot_free(Snapshot *snapshot);

#endif
