#ifndef ATALAYA_RULES_H
#define ATALAYA_RULES_H

#include <stdbool.h>
#include "config.h"
#include "process.h"
#include <time.h>

typedef struct RuleTracker RuleTracker;

bool rules_exceeds(const ProcessInfo *process, const Thresholds *limits);

RuleTracker *rules_tracker_create(const Thresholds *limits);
bool rules_tracker_should_alert(RuleTracker *tracker,
                                const ProcessInfo *process, time_t now);
void rules_tracker_destroy(RuleTracker *tracker);

#endif