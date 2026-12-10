#include <assert.h>
#include <stdio.h>

#include "rules.h"
#include "tracker.h"

int main(void)
{
    Thresholds limits = {0};
    char error[64];
    assert(config_load("config/atalaya.conf", &limits, error, sizeof error) == 0);
    assert(limits.required_samples == 3);
    assert(config_load("no-existe", &limits, error, sizeof error) == -1);

    RuleTracker *tracker = rules_tracker_create(&limits);
    assert(tracker != NULL);
    ProcessInfo process = {.pid = 1, .start_time = 1, .cpu_percent = 99.0};

    assert(!rules_tracker_should_alert(tracker, &process, 1));
    assert(!rules_tracker_should_alert(tracker, &process, 2));
    assert(rules_tracker_should_alert(tracker, &process, 3));
    assert(!rules_tracker_should_alert(tracker, &process, 4));  /* en espera */
    assert(rules_tracker_should_alert(tracker, &process, 63));

    process.cpu_percent = 10.0;                                 /* reinicia */
    assert(!rules_tracker_should_alert(tracker, &process, 200));
    process.cpu_percent = 99.0;
    assert(!rules_tracker_should_alert(tracker, &process, 201));

    rules_tracker_destroy(tracker);

    /* Strategy: cada regla evalúa su recurso por separado. */
    ProcessInfo heavy = {.rss_kb = limits.memory_kb + 1};
    const Rule *rule = rules_first_exceeded(&heavy, &limits);
    assert(rule != NULL && rule->name[0] == 'm');
    heavy.rss_kb = 1;
    assert(rules_first_exceeded(&heavy, &limits) == NULL);
    puts("test_rules: OK");
    return 0;
}