#ifndef ATALAYA_VIEW_H
#define ATALAYA_VIEW_H

#include "config.h"
#include "process.h"

/*
 * Patrón Strategy: la forma de mostrar los procesos es intercambiable.
 * Hoy existe la tabla de texto; la interfaz ncurses será otra View
 * sin que main ni el núcleo cambien.
 */
typedef struct View View;

struct View {
    void (*render)(const View *view, const Snapshot *snapshot,
                   const Thresholds *limits);
    void *context; /* estado propio de cada implementación */
};

#endif
