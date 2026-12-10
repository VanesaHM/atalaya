#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "procfs.h"

int main(void)
{
    /* Nombre con espacios y paréntesis; utime=7, stime=3, starttime=999. */
    const char *text = "42 (mi (app) x) S 1 1 1 0 -1 0 0 0 0 0 "
                       "7 3 0 0 20 0 1 0 999 0 0\n";
    ProcessInfo process = {0};

    assert(procfs_parse_stat(text, &process) == 0);
    assert(strcmp(process.name, "mi (app) x") == 0);
    assert(process.state == 'S');
    assert(process.cpu_ticks == 10);
    assert(process.start_time == 999);
    assert(procfs_parse_stat("basura", &process) == -1);
    puts("test_procfs: OK");
    return 0;
}