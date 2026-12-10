#include <curses.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "alert_client.h"
#include "alert_protocol.h"
#include "ui.h"

typedef void (*KeyAction)(UiState *, Snapshot *, const ClientContext *);

static void quit(UiState *s, Snapshot *p, const ClientContext *c)
{
    (void)p, (void)c;
    s->quit = true;
}

static void sort_cpu(UiState *s, Snapshot *p, const ClientContext *c)
{
    (void)c;
    s->sort = SORT_BY_CPU;
    snapshot_sort(p, s->sort);
    ui_follow_selection(s, p);
}

static void sort_memory(UiState *s, Snapshot *p, const ClientContext *c)
{
    (void)c;
    s->sort = SORT_BY_MEMORY;
    snapshot_sort(p, s->sort);
    ui_follow_selection(s, p);
}

static void up(UiState *s, Snapshot *p, const ClientContext *c) { (void)c; ui_move_selection(s, p, -1); }
static void down(UiState *s, Snapshot *p, const ClientContext *c) { (void)c; ui_move_selection(s, p, 1); }
static void page_up(UiState *s, Snapshot *p, const ClientContext *c) { (void)c; ui_move_selection(s, p, -(long)ui_visible_rows()); }
static void page_down(UiState *s, Snapshot *p, const ClientContext *c) { (void)c; ui_move_selection(s, p, (long)ui_visible_rows()); }

/* Notifica el proceso seleccionado; si el demonio no está, solo lo informa. */
static void notify(UiState *s, Snapshot *p, const ClientContext *c)
{
    if (p->count == 0) {
        return;
    }
    const ProcessInfo *chosen = &p->items[s->selected];
    int32_t status = 0;
    if (alert_client_send(c->socket_path, chosen->pid, chosen->start_time,
                          &status) != 0) {
        snprintf(s->message, sizeof s->message,
                 "Demonio no disponible: %s", strerror(errno));
        return;
    }
    snprintf(s->message, sizeof s->message, "PID %ld: %s",
             (long)chosen->pid, alert_status_text(status));
}

static const struct {
    int key;
    KeyAction action;
} BINDINGS[] = {
    {'q', quit}, {'Q', quit}, {'c', sort_cpu}, {'m', sort_memory},
    {KEY_UP, up}, {'k', up}, {KEY_DOWN, down}, {'j', down},
    {KEY_PPAGE, page_up}, {KEY_NPAGE, page_down},
    {'a', notify}, {'\n', notify}, {KEY_ENTER, notify},
};

void ui_handle_key(UiState *state, int key, Snapshot *snapshot,
                   const ClientContext *context)
{
    for (size_t i = 0; i < sizeof BINDINGS / sizeof BINDINGS[0]; i++) {
        if (BINDINGS[i].key == key) {
            BINDINGS[i].action(state, snapshot, context);
            return;
        }
    }
    if (key == KEY_RESIZE) { /* ncurses ya actualizó LINES y COLS */
        ui_follow_selection(state, snapshot);
    }
}
