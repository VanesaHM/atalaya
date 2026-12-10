#include <curses.h>
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "snapshot.h"
#include "stop_signal.h"
#include "ui.h"

#define MEASURING "Midiendo... (el %CPU aparece tras la primera muestra)"

static volatile sig_atomic_t stop;

static long long now_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long long)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static void start_terminal(void)
{
    initscr();
    cbreak();
    noecho();
    nodelay(stdscr, TRUE); /* getch no bloquea: poll() decide cuándo leer */
    keypad(stdscr, TRUE);
    curs_set(0);
}

/* Toma una muestra nueva, la ordena y mantiene la selección. */
static void refresh_sample(UiState *state, Snapshot *previous, Snapshot *current,
                           const ClientContext *context)
{
    if (sampler_refresh(&context->sampler, previous, current) != 0) {
        snprintf(state->message, sizeof state->message,
                 "Error al leer /proc: %s", strerror(errno));
        return;
    }
    if (strncmp(state->message, MEASURING, sizeof MEASURING - 1) == 0) {
        state->message[0] = '\0'; /* ya hay %CPU: vuelve la ayuda */
    }
    snapshot_sort(current, state->sort);
    ui_follow_selection(state, current);
}

/* Un solo hilo: poll() espera teclas hasta la próxima muestra. */
static void run_loop(UiState *state, Snapshot *previous, Snapshot *current,
                     const ClientContext *context)
{
    View view = view_curses_create(state);
    long long next = now_ms() + context->sampler.interval_ms;
    view.render(&view, current, &context->limits);

    while (!stop && !state->quit) {
        long long wait = next - now_ms();
        struct pollfd input = {.fd = STDIN_FILENO, .events = POLLIN};
        if (poll(&input, 1, wait > 0 ? (int)wait : 0) < 0 && errno != EINTR) {
            break;
        }
        int key;
        while ((key = getch()) != ERR) { /* también recibe KEY_RESIZE */
            ui_handle_key(state, key, current, context);
        }
        if (now_ms() >= next) {
            refresh_sample(state, previous, current, context);
            next = now_ms() + context->sampler.interval_ms;
        }
        view.render(&view, current, &context->limits);
    }
}

int mode_ui(const ClientContext *context)
{
    Snapshot previous = {0};
    Snapshot current = {0};
    if (context->sampler.read(&current) != 0) {
        perror("atalaya");
        return EXIT_FAILURE;
    }
    stop_signal_install(&stop);
    start_terminal();

    UiState state = {.sort = SORT_BY_CPU};
    snprintf(state.message, sizeof state.message, "%s", MEASURING);
    run_loop(&state, &previous, &current, context);

    endwin(); /* restaura la terminal en cualquier salida del bucle */
    snapshot_free(&previous);
    snapshot_free(&current);
    return EXIT_SUCCESS;
}
