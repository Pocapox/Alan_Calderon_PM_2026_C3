#ifndef PING_PONG_GAME_H
#define PING_PONG_GAME_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PONG_MODE_1P = 0,
    PONG_MODE_2P = 1
} PongMode;

typedef enum {
    PONG_DIFF_EASY = 0,
    PONG_DIFF_NORMAL = 1,
    PONG_DIFF_HARD = 2
} PongDifficulty;

typedef enum {
    PONG_SCREEN_MENU = 0,
    PONG_SCREEN_PLAYING = 1,
    PONG_SCREEN_PAUSED = 2,
    PONG_SCREEN_GAMEOVER = 3
} PongScreen;

typedef struct {
    double y;
    int x;
    int height;
} PongPaddle;

typedef struct {
    double x;
    double y;
    double vx;
    double vy;
    double speed;
    double base_speed;
    double max_speed;
} PongBall;

typedef struct {
    int p1_dir; /* -1 arriba, 0 quieto, +1 abajo */
    int p2_dir; /* -1 arriba, 0 quieto, +1 abajo */
} PongInput;

typedef struct {
    int field_w;
    int field_h;
    PongMode mode;
    PongDifficulty difficulty;
    PongScreen screen;
    int menu_cursor;
    int win_score;
    int score_left;
    int score_right;
    int winner; /* 0 = ninguno, 1 = izquierda, 2 = derecha */
    double serve_timer;
    int serve_dir; /* -1 hacia izquierda, +1 hacia derecha */
    int rally_hits;
    PongPaddle left_paddle;
    PongPaddle right_paddle;
    PongBall ball;
} PongGame;

void pong_init(PongGame *game, int field_w, int field_h);
void pong_resize(PongGame *game, int field_w, int field_h);
void pong_start_match(PongGame *game, PongMode mode, PongDifficulty diff, int win_score);
void pong_reset_ball(PongGame *game, int serve_dir);
void pong_move_paddle(PongGame *game, int player_index, double delta_y);
void pong_update_ai(PongGame *game, double dt);
void pong_step(PongGame *game, const PongInput *input, double dt);
void pong_toggle_pause(PongGame *game);

#ifdef __cplusplus
}
#endif

#endif /* PING_PONG_GAME_H */
