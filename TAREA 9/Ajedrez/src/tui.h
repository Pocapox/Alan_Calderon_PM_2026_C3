#ifndef CHESS_TUI_H
#define CHESS_TUI_H

#include "chess.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CHESS_MIN_COLS 74
#define CHESS_MIN_ROWS 22

typedef enum {
    CHESS_SCREEN_MENU = 0,
    CHESS_SCREEN_PLAYING = 1
} ChessScreen;

typedef enum {
    CHESS_UI_NONE = 0,
    CHESS_UI_QUIT = 1,
    CHESS_UI_NEW_GAME = 2,
    CHESS_UI_MENU = 3,
    CHESS_UI_UNDO = 4,
    CHESS_UI_MADE_MOVE = 5
} ChessUiEvent;

typedef struct {
    int term_rows;
    int term_cols;
    bool initialized;
    bool too_small;
    bool use_unicode;

    ChessScreen screen;
    int menu_cursor;

    int cursor_row;
    int cursor_col;
    bool has_selection;
    int sel_row;
    int sel_col;
    ChessMove sel_moves[64];
    int sel_move_count;

    char status_msg[96];
} ChessTui;

bool chess_tui_init(ChessTui *tui);
void chess_tui_shutdown(ChessTui *tui);
void chess_tui_sync_size(ChessTui *tui);
void chess_tui_clear_selection(ChessTui *tui);
PieceType chess_tui_prompt_promotion(ChessTui *tui, PieceColor color);
ChessUiEvent chess_tui_handle_input(ChessTui *tui, ChessGame *game);
void chess_tui_render(const ChessTui *tui, const ChessGame *game);

#ifdef __cplusplus
}
#endif

#endif /* CHESS_TUI_H */
