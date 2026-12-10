#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sort.h"
#include "text.h"

static void test_sort(void)
{
    ProcessInfo items[] = {
        {.pid = 3, .cpu_percent = 10, .rss_kb = 900},
        {.pid = 1, .cpu_percent = 90, .rss_kb = 100},
        {.pid = 2, .cpu_percent = 10, .rss_kb = 500},
    };
    Snapshot snapshot = {.items = items, .count = 3};

    snapshot_sort(&snapshot, SORT_BY_CPU);
    assert(items[0].pid == 1);
    assert(items[1].pid == 2 && items[2].pid == 3); /* empate: por PID */

    snapshot_sort(&snapshot, SORT_BY_MEMORY);
    assert(items[0].pid == 3 && items[1].pid == 2 && items[2].pid == 1);
    assert(strcmp(sort_key_name(SORT_BY_MEMORY), "memoria") == 0);
}

static void test_sanitize(void)
{
    char name[] = "mal\033[2Jo\n\x7f";
    text_sanitize(name);
    assert(strcmp(name, "mal?[2Jo??") == 0);
}

int main(void)
{
    test_sort();
    test_sanitize();
    puts("test_sort: OK");
    return 0;
}
