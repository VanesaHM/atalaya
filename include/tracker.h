#ifndef ATALAYA_TRACKER_H
#define ATALAYA_TRACKER_H

#include <stdbool.h>
#include <time.h>

#include "config.h"
#include "process.h"

/* Tipo opaco: solo tracker.c conoce su contenido. */
typedef struct RuleTracker RuleTracker;

/* Devuelve NULL si no hay memoria. now: segundos de CLOCK_MONOTONIC. */
RuleTracker *rules_tracker_create(const Thresholds *limits);

/* Alerta tras required_samples muestras seguidas y respeta el cooldown. */
bool rules_tracker_should_alert(RuleTracker *tracker,
                                const ProcessInfo *process, time_t now);
void rules_tracker_destroy(RuleTracker *tracker);

#endif
