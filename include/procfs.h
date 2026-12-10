#ifndef ATALAYA_PROCFS_H
#define ATALAYA_PROCFS_H

#include "process.h"

/*
 * Devuelven 0 si todo va bien. Si fallan devuelven -1 y dejan la causa
 * en errno (ENOENT o ESRCH: el proceso ya no existe).
 * El Snapshot debe inicializarse en {0} y liberarse con snapshot_free().
 */
int procfs_read_process(pid_t pid, ProcessInfo *out);
int procfs_read_snapshot(Snapshot *out);
void snapshot_free(Snapshot *snapshot);

int procfs_parse_stat(const char *text, ProcessInfo *out);

#endif