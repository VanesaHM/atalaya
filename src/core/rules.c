#include "rules.h"

static bool cpu_exceeds(const ProcessInfo *process, const Thresholds *limits)
{
    return process->cpu_percent > limits->cpu_percent;
}

static bool memory_exceeds(const ProcessInfo *process, const Thresholds *limits)
{
    return process->rss_kb > limits->memory_kb;
}

static const Rule RULES[] = {
    {"cpu", cpu_exceeds},
    {"memoria", memory_exceeds},
};

const Rule *rules_all(size_t *count)
{
    *count = sizeof RULES / sizeof RULES[0];
    return RULES;
}

const Rule *rules_first_exceeded(const ProcessInfo *process,
                                 const Thresholds *limits)
{
    size_t count = 0;
    const Rule *rules = rules_all(&count);
    for (size_t i = 0; i < count; i++) {
        if (rules[i].exceeds(process, limits)) {
            return &rules[i];
        }
    }
    return NULL;
}

bool rules_exceeds(const ProcessInfo *process, const Thresholds *limits)
{
    return rules_first_exceeded(process, limits) != NULL;
}
