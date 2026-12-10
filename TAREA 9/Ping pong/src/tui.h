#ifndef PING_PONG_TUI_H
#define PING_PONG_TUI_H

#include "game.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PONG_MIN_COLS 60
#define PONG_MIN_ROWS 20

typedef enum {
    PONG_CMD_NONE = 0,
    PONG_CMD_QUIT = 1,
    PONG_CMD_TOGGLE_PAUSE = 2,
    PONG_CMD_RESTART = 3,
    PONG_CMD_MENU = 4
} PongCommand;

typedef struct {
    int term_rows;
    int term_cols;
    bool initialized;
    bool too_small;
} PongTui;

bool pong_tui_init(PongTui *tui);
void pong_tui_shutdown(PongTui *tui);
void pong_tui_sync_size(PongTui *tui, PongGame *game);
PongCommand pong_tui_poll_input(PongTui *tui, PongGame *game, PongInput *input);
void pong_tui_render(const PongTui *tui, const PongGame *game);

#ifdef __cplusplus
}
#endif

#endif /* PING_PONG_TUI_H */
