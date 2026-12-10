#include "view_table.h"

#include "rules.h"
#include "text.h"

static void render_table(const View *view, const Snapshot *snapshot,
                         const Thresholds *limits)
{
    FILE *stream = view->context;
    fprintf(stream, "  %7s %6s %2s %6s %10s %s\n",
            "PID", "UID", "S", "CPU%", "RSS(kB)", "NOMBRE");
    for (size_t i = 0; i < snapshot->count; i++) {
        const ProcessInfo *p = &snapshot->items[i];
        char name[PROCESS_NAME_MAX];
        snprintf(name, sizeof name, "%s", p->name);
        text_sanitize(name);
        fprintf(stream, "%c %7ld %6u %2c %6.1f %10lu %s\n",
                rules_exceeds(p, limits) ? '!' : ' ', (long)p->pid,
                (unsigned)p->uid, p->state, p->cpu_percent, p->rss_kb, name);
    }
}

View view_table_create(FILE *stream)
{
    return (View){.render = render_table, .context = stream};
}
