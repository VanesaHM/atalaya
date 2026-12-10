#include "grow.h"

#include <stdint.h>
#include <stdlib.h>

void *grow_if_full(void *items, size_t count, size_t *capacity,
                   size_t item_size, size_t initial)
{
    if (count < *capacity) {
        return items;
    }
    size_t new_capacity = *capacity ? *capacity * 2 : initial;
    if (new_capacity < *capacity || new_capacity > SIZE_MAX / item_size) {
        return NULL; /* desbordaría el tamaño en bytes */
    }
    void *grown = realloc(items, new_capacity * item_size);
    if (grown != NULL) {
        *capacity = new_capacity;
    }
    return grown;
}
