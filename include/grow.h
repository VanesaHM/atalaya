#ifndef ATALAYA_GROW_H
#define ATALAYA_GROW_H

#include <stddef.h>

/*
 * Asegura espacio para un elemento más en un arreglo dinámico.
 * Si count < *capacity devuelve items sin cambios; si no, duplica la
 * capacidad (o usa initial) y actualiza *capacity.
 * Devuelve el arreglo (posiblemente movido) o NULL si no hay memoria;
 * en ese caso items sigue siendo válido.
 */
void *grow_if_full(void *items, size_t count, size_t *capacity,
                   size_t item_size, size_t initial);

#endif
