#include <curses.h>
#include <stdio.h>

#include "rules.h"
#include "text.h"
#include "ui.h"

#define LINE_SIZE 256
#define PAIR_EXCEEDED 1
#define HELP "flechas mover  c CPU  m memoria  a/Enter alertar  q salir"

static void draw_header(const UiState *state, const Snapshot *snapshot,
                        const Thresholds *limits)
{
    char line[LINE_SIZE];
    snprintf(line, sizeof line,
             "Atalaya  %zu procesos  orden: %s  umbral: CPU>%.0f%% RSS>%lukB",
             snapshot->count, sort_key_name(state->sort),
             limits->cpu_percent, limits->memory_kb);
    mvaddnstr(0, 0, line, COLS);
    snprintf(line, sizeof line, "  %7s %6s %2s %6s %10s %s",
             "PID", "UID", "S", "CPU%", "RSS(kB)", "NOMBRE");
    attron(A_BOLD);
    mvaddnstr(1, 0, line, COLS);
    attroff(A_BOLD);
}

static void draw_row(int y, const ProcessInfo *p, bool exceeded, bool selected)
{
    char name[PROCESS_NAME_MAX];
    char line[LINE_SIZE];
    snprintf(name, sizeof name, "%s", p->name);
    text_sanitize(name);
    snprintf(line, sizeof line, "%c %7ld %6u %2c %6.1f %10lu %s",
             exceeded ? '!' : ' ', (long)p->pid, (unsigned)p->uid, p->state,
             p->cpu_percent, p->rss_kb, name);

    attr_t style = (selected ? A_REVERSE : A_NORMAL) |
                   (exceeded ? A_BOLD | COLOR_PAIR(PAIR_EXCEEDED) : A_NORMAL);
    attron(style);
    mvaddnstr(y, 0, line, COLS);
    if (selected) {
        clrtoeol(); /* la barra de selección ocupa todo el ancho */
    }
    attroff(style);
}

static void render_curses(const View *view, const Snapshot *snapshot,
                          const Thresholds *limits)
{
    const UiState *state = view->context;
    erase();
    draw_header(state, snapshot, limits);

    size_t rows = ui_visible_rows();
    for (size_t row = 0; row < rows && state->top + row < snapshot->count; row++) {
        size_t index = state->top + row;
        const ProcessInfo *p = &snapshot->items[index];
        draw_row((int)row + 2, p, rules_exceeds(p, limits),
                 index == state->selected);
    }
    mvaddnstr(LINES - 1, 0, state->message[0] ? state->message : HELP, COLS);
    refresh();
}

View view_curses_create(UiState *state)
{
    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(PAIR_EXCEEDED, COLOR_RED, -1);
    }
    return (View){.render = render_curses, .context = state};
}
