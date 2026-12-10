#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "rules.h"
#include "tracker.h"

static const Thresholds LIMITS = {.cpu_percent = 80, .memory_kb = 500000,
                                  .required_samples = 3, .cooldown_seconds = 60};

static void test_strategy(void)
{
    ProcessInfo process = {.rss_kb = LIMITS.memory_kb + 1};
    const Rule *rule = rules_first_exceeded(&process, &LIMITS);
    assert(rule != NULL && strcmp(rule->name, "memoria") == 0);

    process = (ProcessInfo){.cpu_percent = 99.0};
    rule = rules_first_exceeded(&process, &LIMITS);
    assert(rule != NULL && strcmp(rule->name, "cpu") == 0);

    process.cpu_percent = LIMITS.cpu_percent; /* igual no supera */
    assert(rules_first_exceeded(&process, &LIMITS) == NULL);
}

static void test_tracker(void)
{
    RuleTracker *tracker = rules_tracker_create(&LIMITS);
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
}

int main(void)
{
    test_strategy();
    test_tracker();
    puts("test_rules: OK");
    return 0;
}
