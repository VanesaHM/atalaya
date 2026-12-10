#include "config.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "text.h"

#define LINE_SIZE 128

/* Cada clave sabe validar su rango y guardarse: agregar una clave nueva
 * es agregar una fila, sin modificar el parser (abierto/cerrado). */
typedef struct {
    const char *name;
    unsigned long max;
    void (*store)(Thresholds *out, unsigned long value);
} Field;

static void store_cpu(Thresholds *o, unsigned long v) { o->cpu_percent = (double)v; }
static void store_memory(Thresholds *o, unsigned long v) { o->memory_kb = v; }
static void store_samples(Thresholds *o, unsigned long v) { o->required_samples = (unsigned)v; }
static void store_cooldown(Thresholds *o, unsigned long v) { o->cooldown_seconds = (unsigned)v; }

static const Field FIELDS[] = {
    {"cpu_percent", UINT_MAX, store_cpu},
    {"memory_kb", ULONG_MAX, store_memory},
    {"required_samples", UINT_MAX, store_samples},
    {"cooldown_seconds", UINT_MAX, store_cooldown},
};
#define FIELD_COUNT (sizeof FIELDS / sizeof FIELDS[0])

/* Interpreta "clave=valor" y marca en seen la clave leída. */
static int parse_line(char *line, Thresholds *out, unsigned *seen)
{
    char *separator = strchr(line, '=');
    if (separator == NULL) {
        return -1;
    }
    *separator = '\0';

    for (size_t i = 0; i < FIELD_COUNT; i++) {
        unsigned long value = 0;
        if (strcmp(line, FIELDS[i].name) == 0) {
            if (text_parse_positive(separator + 1, FIELDS[i].max, &value) != 0) {
                return -1;
            }
            FIELDS[i].store(out, value);
            *seen |= 1u << i;
            return 0;
        }
    }
    return -1;
}

static int parse_stream(FILE *stream, Thresholds *out, char *error, size_t size)
{
    char line[LINE_SIZE];
    unsigned seen = 0;

    for (int number = 1; fgets(line, sizeof line, stream) != NULL; number++) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] != '\0' && line[0] != '#' && parse_line(line, out, &seen) != 0) {
            snprintf(error, size, "línea %d inválida", number);
            return -1;
        }
    }
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        if ((seen & (1u << i)) == 0) {
            snprintf(error, size, "falta la clave %s", FIELDS[i].name);
            return -1;
        }
    }
    return 0;
}

int config_load(const char *path, Thresholds *out, char *error, size_t error_size)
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
