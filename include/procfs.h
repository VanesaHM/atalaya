#ifndef ATALAYA_PROCFS_H
#define ATALAYA_PROCFS_H

#include "process.h"
#include "snapshot.h"

/*
 * Devuelven 0 si todo va bien. Si fallan devuelven -1 y dejan la causa
 * en errno (ENOENT o ESRCH: el proceso ya no existe).
 * El Snapshot debe inicializarse en {0} y liberarse con snapshot_free().
 */
int procfs_read_process(pid_t pid, ProcessInfo *out);
int procfs_read_snapshot(Snapshot *out);

/* Parseo puro del contenido de /proc/<pid>/stat y /proc/<pid>/status. */
int procfs_parse_stat(const char *text, ProcessInfo *out);
int procfs_parse_status(const char *text, ProcessInfo *out);

#endif
