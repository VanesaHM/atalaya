#include "tracker.h"

#include <stdlib.h>

#include "entry_table.h"
#include "rules.h"

/* Margen antes de reutilizar la entrada de un proceso que ya no aparece. */
#define STALE_MARGIN_SECONDS 60

struct RuleTracker {
    Thresholds limits;
    EntryTable table;
};

RuleTracker *rules_tracker_create(const Thresholds *limits)
{
    RuleTracker *tracker = calloc(1, sizeof *tracker);
    if (tracker != NULL) {
        tracker->limits = *limits;
    }
    return tracker;
}

static bool in_cooldown(const RuleTracker *tracker, const Entry *entry, time_t now)
{
    return entry->alerted &&
           now - entry->last_alert < (time_t)tracker->limits.cooldown_seconds;
}

/* Busca la entrada del proceso; solo crea una si supera un umbral. */
static Entry *entry_for(RuleTracker *tracker, const ProcessInfo *process,
                        bool exceeds, time_t now)
{
    Entry *entry = entry_table_find(&tracker->table, process);
    if (entry == NULL && exceeds) {
        time_t stale = (time_t)tracker->limits.cooldown_seconds + STALE_MARGIN_SECONDS;
        entry = entry_table_claim(&tracker->table, process, now, stale);
    }
    return entry;
}

bool rules_tracker_should_alert(RuleTracker *tracker,
                                const ProcessInfo *process, time_t now)
{
    bool exceeds = rules_exceeds(process, &tracker->limits);
    Entry *entry = entry_for(tracker, process, exceeds, now);
    if (entry == NULL) {
        return false;
    }
    entry->last_seen = now;
    if (!exceeds) {
        entry->streak = 0;
        return false;
    }
    if (entry->streak < tracker->limits.required_samples) {
        entry->streak++;
    }
    if (entry->streak < tracker->limits.required_samples ||
        in_cooldown(tracker, entry, now)) {
        return false;
    }
    entry->alerted = true;
    entry->last_alert = now;
    return true;
}

void rules_tracker_destroy(RuleTracker *tracker)
{
    if (tracker != NULL) {
        entry_table_free(&tracker->table);
        free(tracker);
    }
}
