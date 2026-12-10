#include "rules.h"

#include <stdlib.h>

/* Margen antes de reutilizar la entrada de un proceso que ya no aparece. */
#define STALE_MARGIN_SECONDS 60

typedef struct {
    pid_t pid;
    unsigned long long start_time;
    unsigned streak;
    bool alerted;
    time_t last_alert;
    time_t last_seen;
} Entry;

struct RuleTracker {
    Thresholds limits;
    Entry *entries;
    size_t count;
    size_t capacity;
};

bool rules_exceeds(const ProcessInfo *process, const Thresholds *limits)
{
    return process->cpu_percent > limits->cpu_percent ||
           process->rss_kb > limits->memory_kb;
}

RuleTracker *rules_tracker_create(const Thresholds *limits)
{
    RuleTracker *tracker = calloc(1, sizeof *tracker);
    if (tracker != NULL) {
        tracker->limits = *limits;
    }
    return tracker;
}

static Entry *find_entry(RuleTracker *tracker, const ProcessInfo *process)
{
    for (size_t i = 0; i < tracker->count; i++) {
        Entry *entry = &tracker->entries[i];
        if (entry->pid == process->pid &&
            entry->start_time == process->start_time) {
            return entry;
        }
    }
    return NULL;
}

/* Devuelve una entrada libre: una obsoleta o una nueva. */
static Entry *free_entry(RuleTracker *tracker, time_t now)
{
    time_t limit = (time_t)tracker->limits.cooldown_seconds + STALE_MARGIN_SECONDS;
    for (size_t i = 0; i < tracker->count; i++) {
        if (now - tracker->entries[i].last_seen > limit) {
            return &tracker->entries[i];
        }
    }
    if (tracker->count == tracker->capacity) {
        size_t capacity = tracker->capacity ? tracker->capacity * 2 : 16;
        Entry *entries = realloc(tracker->entries, capacity * sizeof *entries);
        if (entries == NULL) {
            return NULL;
        }
        tracker->entries = entries;
        tracker->capacity = capacity;
    }
    return &tracker->entries[tracker->count++];
}

bool rules_tracker_should_alert(RuleTracker *tracker,
                                const ProcessInfo *process, time_t now)
{
    Entry *entry = find_entry(tracker, process);

    if (!rules_exceeds(process, &tracker->limits)) {
        if (entry != NULL) {
            entry->streak = 0;
            entry->last_seen = now;
        }
        return false;
    }
    if (entry == NULL) {
        entry = free_entry(tracker, now);
        if (entry == NULL) {
            return false;
        }
        *entry = (Entry){.pid = process->pid, .start_time = process->start_time};
    }
    entry->last_seen = now;
    if (entry->streak < tracker->limits.required_samples) {
        entry->streak++;
    }
    if (entry->streak < tracker->limits.required_samples ||
        (entry->alerted &&
         now - entry->last_alert < (time_t)tracker->limits.cooldown_seconds)) {
        return false;
    }
    entry->alerted = true;
    entry->last_alert = now;
    return true;
}

void rules_tracker_destroy(RuleTracker *tracker)
{
    if (tracker != NULL) {
        free(tracker->entries);
        free(tracker);
    }
}