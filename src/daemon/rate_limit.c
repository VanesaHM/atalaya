#include "rate_limit.h"

#include <stdlib.h>

#include "grow.h"

#define INITIAL_CAPACITY 16

typedef struct {
    uid_t uid;
    pid_t pid;
    unsigned long long start_time;
    time_t last_alert;
} Record;

struct RateLimiter {
    unsigned window;
    Record *records;
    size_t count;
    size_t capacity;
};

RateLimiter *rate_limiter_create(unsigned window_seconds)
{
    RateLimiter *limiter = calloc(1, sizeof *limiter);
    if (limiter != NULL) {
        limiter->window = window_seconds;
    }
    return limiter;
}

static Record *find(RateLimiter *limiter, uid_t uid, pid_t pid,
                    unsigned long long start_time)
{
    for (size_t i = 0; i < limiter->count; i++) {
        Record *r = &limiter->records[i];
        if (r->uid == uid && r->pid == pid && r->start_time == start_time) {
            return r;
        }
    }
    return NULL;
}

static bool expired(const RateLimiter *limiter, const Record *r, time_t now)
{
    return now - r->last_alert >= (time_t)limiter->window;
}

bool rate_limiter_blocked(RateLimiter *limiter, uid_t uid, pid_t pid,
                          unsigned long long start_time, time_t now)
{
    const Record *r = find(limiter, uid, pid, start_time);
    return r != NULL && !expired(limiter, r, now);
}

/* Reutiliza un registro vencido para que la tabla no crezca sin límite. */
static Record *slot(RateLimiter *limiter, time_t now)
{
    for (size_t i = 0; i < limiter->count; i++) {
        if (expired(limiter, &limiter->records[i], now)) {
            return &limiter->records[i];
        }
    }
    Record *records = grow_if_full(limiter->records, limiter->count,
                                   &limiter->capacity, sizeof *records,
                                   INITIAL_CAPACITY);
    if (records == NULL) {
        return NULL;
    }
    limiter->records = records;
    return &limiter->records[limiter->count++];
}

int rate_limiter_record(RateLimiter *limiter, uid_t uid, pid_t pid,
                        unsigned long long start_time, time_t now)
{
    Record *r = find(limiter, uid, pid, start_time);
    if (r == NULL && (r = slot(limiter, now)) == NULL) {
        return -1;
    }
    *r = (Record){.uid = uid, .pid = pid, .start_time = start_time,
                  .last_alert = now};
    return 0;
}

void rate_limiter_destroy(RateLimiter *limiter)
{
    if (limiter != NULL) {
        free(limiter->records);
        free(limiter);
    }
}
