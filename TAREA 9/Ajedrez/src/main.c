#include "ai.h"
#include "chess.h"
#include "tui.h"

#include <stdio.h>
#include <string.h>

static void print_help(void) {
    printf("Ajedrez TUI (C + PDCurses)\n");
    printf("Uso: chess.exe [--help] [--self-check]\n");
    printf("Controles:\n");
    printf("  Menu:      Flechas o W/S, Enter para iniciar, Q para salir\n");
    printf("  Tablero:   Flechas o WASD para mover cursor, clic izquierdo (si aplica)\n");
    printf("  Jugar:     Enter/Espacio para seleccionar pieza y destino, Esc para cancelar\n");
    printf("  Opciones:  Z/U (Deshacer), G (ASCII/Unicode), R (Reiniciar), M (Menu), Q (Salir)\n");
}

static int run_self_check(void) {
    ChessGame g;
    chess_init(&g, CHESS_MODE_1P_AI, 2);
    if (!chess_make_move_coords(&g, 6, 4, 4, 4, PIECE_NONE)) return 1;
    ChessMove ai_move;
    if (!chess_ai_choose_move(&g.state, g.ai_depth, &ai_move)) return 1;
    if (!chess_make_move(&g, &ai_move)) return 1;
    printf("chess self-check OK (moves=%d last=%s)\n",
           g.history_count, g.history[g.history_count - 1].notation);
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

    ChessTui tui;
    if (!chess_tui_init(&tui)) {
        fprintf(stderr, "Error: no se pudo inicializar PDCurses TUI.\n");
        return 1;
    }

    ChessGame game;
    chess_init(&game, CHESS_MODE_1P_AI, 3);

    bool running = true;
    while (running) {
        chess_tui_render(&tui, &game);

        if (tui.screen == CHESS_SCREEN_PLAYING &&
            game.mode == CHESS_MODE_1P_AI &&
            game.state.turn == COLOR_BLACK &&
            (game.status == CHESS_STATUS_PLAYING || game.status == CHESS_STATUS_CHECK)) {
            ChessMove ai_move;
            if (chess_ai_choose_move(&game.state, game.ai_depth, &ai_move)) {
                if (chess_make_move(&game, &ai_move)) {
                    snprintf(tui.status_msg, sizeof(tui.status_msg), "IA jugo: %s",
                             game.history[game.history_count - 1].notation);
                }
            }
            continue;
        }

        ChessUiEvent ev = chess_tui_handle_input(&tui, &game);
        if (ev == CHESS_UI_QUIT) {
            running = false;
        } else if (ev == CHESS_UI_UNDO) {
            chess_tui_clear_selection(&tui);
            if (game.mode == CHESS_MODE_1P_AI) {
                /* Deshacer respuesta de la IA + jugada del jugador si aplica */
                bool undone = chess_undo_move(&game);
                if (undone && game.state.turn == COLOR_BLACK) {
                    chess_undo_move(&game);
                }
                snprintf(tui.status_msg, sizeof(tui.status_msg),
                         undone ? "Ultima jugada deshecha." : "No hay jugadas para deshacer.");
            } else {
                bool undone = chess_undo_move(&game);
                snprintf(tui.status_msg, sizeof(tui.status_msg),
                         undone ? "Ultima jugada deshecha." : "No hay jugadas para deshacer.");
            }
        }
    }

    chess_tui_shutdown(&tui);
    return 0;
}
