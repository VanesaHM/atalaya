#ifndef ATALAYA_ALERT_H
#define ATALAYA_ALERT_H

#include <stdint.h>

#define ALERT_RUNTIME_DIR "/run/atalaya"
#define ALERT_SOCKET_PATH ALERT_RUNTIME_DIR "/atalaya.sock"
#define ALERT_PROTOCOL_VERSION 1

/* El cliente solo identifica el proceso; el demonio vuelve a medirlo. */
typedef struct {
    uint32_t version;
    int32_t pid;
    uint64_t start_time;
} AlertRequest;

typedef enum {
    ALERT_ACCEPTED = 0,
    ALERT_BELOW_THRESHOLD = 1,
    ALERT_PROCESS_GONE = 2,
    ALERT_RATE_LIMITED = 3,
    ALERT_INVALID = 4
} AlertStatus;

#endif