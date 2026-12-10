#ifndef ATALAYA_UI_H
#define ATALAYA_UI_H

#include <stdbool.h>

#include "client.h"
#include "sort.h"
#include "view.h"

#define UI_MESSAGE_SIZE 160

/* Estado de la interfaz. La selección se guarda por (pid, start_time)
 * porque los índices cambian en cada muestra y al reordenar. */
typedef struct {
    SortKey sort;
    size_t selected;
    size_t top; /* primera fila visible */
    pid_t pid;
    unsigned long long start_time;
    char message[UI_MESSAGE_SIZE];
    bool quit;
} UiState;

/* Filas disponibles para procesos en la terminal actual. */
size_t ui_visible_rows(void);

/* Tras una muestra nueva: reubica la selección y ajusta el desplazamiento. */
void ui_follow_selection(UiState *state, const Snapshot *snapshot);

/* Mueve la selección delta filas (negativo = hacia arriba). */
void ui_move_selection(UiState *state, const Snapshot *snapshot, long delta);

/* Aplica una tecla (tabla de órdenes en ui_keys.c). */
void ui_handle_key(UiState *state, int key, Snapshot *snapshot,
                   const ClientContext *context);

/* Vista ncurses que dibuja el estado indicado. */
View view_curses_create(UiState *state);

#endif
