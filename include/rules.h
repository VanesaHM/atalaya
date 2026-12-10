#ifndef ATALAYA_RULES_H
#define ATALAYA_RULES_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"
#include "process.h"

/*
 * Patrón Strategy: cada regla sabe evaluar un recurso. Para vigilar un
 * recurso nuevo se agrega una regla a la tabla de rules.c sin tocar a
 * quienes las usan (principio abierto/cerrado).
 */
typedef bool (*RuleCheck)(const ProcessInfo *process, const Thresholds *limits);

typedef struct {
    const char *name;
    RuleCheck exceeds;
} Rule;

/* Devuelve la tabla de reglas y su tamaño en count. */
const Rule *rules_all(size_t *count);

/* Devuelve la primera regla que el proceso supera, o NULL. */
const Rule *rules_first_exceeded(const ProcessInfo *process,
                                 const Thresholds *limits);

bool rules_exceeds(const ProcessInfo *process, const Thresholds *limits);

#endif
