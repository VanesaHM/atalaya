#include "sort.h"

#include <stdlib.h>

typedef int (*Comparator)(const void *a, const void *b);

static int by_pid(const ProcessInfo *a, const ProcessInfo *b)
{
    return (a->pid > b->pid) - (a->pid < b->pid);
}

static int by_cpu(const void *left, const void *right)
{
    const ProcessInfo *a = left;
    const ProcessInfo *b = right;
    int order = (a->cpu_percent < b->cpu_percent) - (a->cpu_percent > b->cpu_percent);
    return order != 0 ? order : by_pid(a, b);
}

static int by_memory(const void *left, const void *right)
{
    const ProcessInfo *a = left;
    const ProcessInfo *b = right;
    int order = (a->rss_kb < b->rss_kb) - (a->rss_kb > b->rss_kb);
    return order != 0 ? order : by_pid(a, b);
}

static const struct {
    const char *name;
    Comparator compare;
} STRATEGIES[SORT_KEY_COUNT] = {
    [SORT_BY_CPU] = {"CPU", by_cpu},
    [SORT_BY_MEMORY] = {"memoria", by_memory},
};

void snapshot_sort(Snapshot *snapshot, SortKey key)
{
    if (snapshot->count > 1) {
        qsort(snapshot->items, snapshot->count, sizeof *snapshot->items,
              STRATEGIES[key].compare);
    }
}

const char *sort_key_name(SortKey key)
{
    return STRATEGIES[key].name;
}
