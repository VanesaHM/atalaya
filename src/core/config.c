#include "config.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_SIZE 128
#define KEY_COUNT 4

static const char *const KEYS[KEY_COUNT] = {
    "cpu_percent", "memory_kb", "required_samples", "cooldown_seconds"};

/* Acepta solo enteros positivos que no superen max. */
static int parse_number(const char *text, unsigned long max, unsigned long *out)
{
    char *end = NULL;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);
    if (text[0] < '0' || text[0] > '9' || *end != '\0' || errno != 0 ||
        value == 0 || value > max) {
        return -1;
    }
    *out = value;
    return 0;
}

static void store(Thresholds *out, size_t key, unsigned long value)
{
    switch (key) {
    case 0: out->cpu_percent = (double)value; break;
    case 1: out->memory_kb = value; break;
    case 2: out->required_samples = (unsigned)value; break;
    default: out->cooldown_seconds = (unsigned)value; break;
    }
}

/* Interpreta "clave=valor" y marca en seen la clave leída. */
static int parse_line(char *line, Thresholds *out, unsigned *seen)
{
    char *separator = strchr(line, '=');
    if (separator == NULL) {
        return -1;
    }
    *separator = '\0';

    for (size_t key = 0; key < KEY_COUNT; key++) {
        if (strcmp(line, KEYS[key]) != 0) {
            continue;
        }
        unsigned long max = key == 1 ? ULONG_MAX : UINT_MAX;
        unsigned long value = 0;
        if (parse_number(separator + 1, max, &value) != 0) {
            return -1;
        }
        store(out, key, value);
        *seen |= 1u << key;
        return 0;
    }
    return -1;
}

static int parse_stream(FILE *stream, Thresholds *out,
                        char *error, size_t error_size)
{
    char line[LINE_SIZE];
    unsigned seen = 0;

    for (int number = 1; fgets(line, sizeof line, stream) != NULL; number++) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        if (parse_line(line, out, &seen) != 0) {
            snprintf(error, error_size, "línea %d inválida", number);
            return -1;
        }
    }
    for (size_t key = 0; key < KEY_COUNT; key++) {
        if ((seen & (1u << key)) == 0) {
            snprintf(error, error_size, "falta la clave %s", KEYS[key]);
            return -1;
        }
    }
    return 0;
}

int config_load(const char *path, Thresholds *out,
                char *error, size_t error_size)
{
    FILE *stream = fopen(path, "r");
    if (stream == NULL) {
        snprintf(error, error_size, "%s", strerror(errno));
        return -1;
    }
    Thresholds loaded = {0};
    int result = parse_stream(stream, &loaded, error, error_size);
    fclose(stream);

    if (result == 0) {
        *out = loaded;
    }
    return result;
}