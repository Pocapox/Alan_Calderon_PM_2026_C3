#include "game.h"
#include "tui.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static double now_seconds(void) {
    static LARGE_INTEGER freq;
    static int init = 0;
    if (!init) {
        QueryPerformanceFrequency(&freq);
        init = 1;
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
}
static void sleep_ms(unsigned int ms) {
    Sleep(ms);
}
#else
#include <time.h>
#include <unistd.h>
static double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}
static void sleep_ms(unsigned int ms) {
    usleep(ms * 1000);
}
#endif

static void print_help(void) {
    printf("Ping Pong TUI (C + PDCurses)\n");
    printf("Uso: ping_pong.exe [--help] [--self-check]\n");
    printf("Controles:\n");
    printf("  Menu:       Flechas o W/S, Enter para iniciar, Q para salir\n");
    printf("  Jugador 1:  W / S (o Flechas en modo 1P)\n");
    printf("  Jugador 2:  Flecha Arriba/Abajo o I / K\n");
    printf("  Partida:    P/Espacio (Pausa), R (Reiniciar), M (Menu), Q (Salir)\n");
}

static int run_self_check(void) {
    PongGame g;
    pong_init(&g, 70, 20);
    pong_start_match(&g, PONG_MODE_1P, PONG_DIFF_NORMAL, 7);
    PongInput in = {0, 0};
    for (int i = 0; i < 120; i++) {
        pong_step(&g, &in, 1.0 / 60.0);
    }
    printf("ping_pong self-check OK (ball=%.2f,%.2f hits=%d)\n", g.ball.x, g.ball.y, g.rally_hits);
    return 0;
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_help();
            return 0;
        }
        if (strcmp(argv[i], "--self-check") == 0) {
            return run_self_check();
        }
    }

    PongTui tui;
    if (!pong_tui_init(&tui)) {
        fprintf(stderr, "Error: no se pudo inicializar PDCurses TUI.\n");
        return 1;
    }

    PongGame game;
    pong_init(&game, 70, 20);
    pong_tui_sync_size(&tui, &game);

    const double target_dt = 1.0 / 60.0;
    double prev_time = now_seconds();
    bool running = true;

    while (running) {
        double cur_time = now_seconds();
        double dt = cur_time - prev_time;
        prev_time = cur_time;
        if (dt > 0.05) dt = 0.05;

        PongInput input = {0, 0};
        PongCommand cmd = pong_tui_poll_input(&tui, &game, &input);

        if (cmd == PONG_CMD_QUIT) {
            running = false;
            continue;
        } else if (cmd == PONG_CMD_TOGGLE_PAUSE) {
            pong_toggle_pause(&game);
        } else if (cmd == PONG_CMD_RESTART) {
            pong_start_match(&game, game.mode, game.difficulty, game.win_score);
        } else if (cmd == PONG_CMD_MENU) {
            game.screen = PONG_SCREEN_MENU;
        }

        if (!tui.too_small && game.screen == PONG_SCREEN_PLAYING) {
            /* Paso de paleta responsivo ante pulsación discreta + paso continuo */
            pong_step(&game, &input, dt);
        }

        pong_tui_render(&tui, &game);

        double frame_elapsed = now_seconds() - cur_time;
        if (frame_elapsed < target_dt) {
            unsigned int ms = (unsigned int)((target_dt - frame_elapsed) * 1000.0);
            if (ms > 0) sleep_ms(ms);
        }
    }

    pong_tui_shutdown(&tui);
    return 0;
}
