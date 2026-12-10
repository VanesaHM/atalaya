#include <curses.h>

#include "ui.h"

#define CHROME_ROWS 3 /* encabezado, títulos de columna y pie */

size_t ui_visible_rows(void)
{
    return LINES > CHROME_ROWS ? (size_t)(LINES - CHROME_ROWS) : 1;
}

/* Mantiene la fila seleccionada dentro de la ventana visible. */
static void clamp(UiState *state, const Snapshot *snapshot)
{
    if (snapshot->count == 0) {
        state->selected = state->top = 0;
        return;
    }
    if (state->selected >= snapshot->count) {
        state->selected = snapshot->count - 1;
    }
    size_t rows = ui_visible_rows();
    if (state->selected < state->top) {
        state->top = state->selected;
    } else if (state->selected >= state->top + rows) {
        state->top = state->selected - rows + 1;
    }
    const ProcessInfo *chosen = &snapshot->items[state->selected];
    state->pid = chosen->pid;
    state->start_time = chosen->start_time;
}

void ui_follow_selection(UiState *state, const Snapshot *snapshot)
{
    for (size_t i = 0; i < snapshot->count; i++) {
        if (snapshot->items[i].pid == state->pid &&
            snapshot->items[i].start_time == state->start_time) {
            state->selected = i;
            break;
        }
    }
    clamp(state, snapshot); /* si el proceso terminó, queda en su posición */
}

void ui_move_selection(UiState *state, const Snapshot *snapshot, long delta)
{
    if (delta < 0 && (size_t)-delta > state->selected) {
        state->selected = 0;
    } else {
        state->selected += (size_t)delta; /* el exceso lo corrige clamp */
    }
    clamp(state, snapshot);
}
