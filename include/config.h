#ifndef ATALAYA_CONFIG_H
#define ATALAYA_CONFIG_H

#include <stddef.h>

typedef struct {
    double cpu_percent;
    unsigned long memory_kb;
    unsigned required_samples; /* muestras seguidas antes de alertar */
    unsigned cooldown_seconds; /* espera antes de repetir */
} Thresholds;

/* Si falla, devuelve -1 y describe el problema en error. */
int config_load(const char *path, Thresholds *out,
                char *error, size_t error_size);

#endif