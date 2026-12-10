#ifndef ATALAYA_SORT_H
#define ATALAYA_SORT_H

#include "process.h"

/* Strategy de orden: cada criterio es un comparador de qsort. */
typedef enum { SORT_BY_CPU = 0, SORT_BY_MEMORY = 1, SORT_KEY_COUNT } SortKey;

/* Ordena de mayor a menor según key; empata por PID ascendente. */
void snapshot_sort(Snapshot *snapshot, SortKey key);

const char *sort_key_name(SortKey key);

#endif
