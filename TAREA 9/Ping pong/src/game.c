#include "game.h"

#include <math.h>
#include <stddef.h>

static double clamp_double(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void launch_ball(PongGame *game, int dir) {
    double angle = (game->rally_hits % 2 == 0) ? 0.28 : -0.28;
    game->ball.speed = game->ball.base_speed;
    game->ball.vx = (dir >= 0 ? 1.0 : -1.0) * game->ball.speed * cos(angle);
    game->ball.vy = game->ball.speed * sin(angle) * 0.65;
}

void pong_init(PongGame *game, int field_w, int field_h) {
    if (!game) return;
    game->field_w = clamp_int(field_w, 40, 120);
    game->field_h = clamp_int(field_h, 12, 40);
    game->mode = PONG_MODE_1P;
    game->difficulty = PONG_DIFF_NORMAL;
    game->screen = PONG_SCREEN_MENU;
    game->menu_cursor = 0;
    game->win_score = 7;
    game->score_left = 0;
    game->score_right = 0;
    game->winner = 0;
    game->serve_timer = 0.0;
    game->serve_dir = 1;
    game->rally_hits = 0;

    int pad_h = clamp_int(game->field_h / 4, 3, 6);
    game->left_paddle.x = 2;
    game->left_paddle.height = pad_h;
    game->left_paddle.y = (game->field_h - pad_h) / 2.0;

    game->right_paddle.x = game->field_w - 3;
    game->right_paddle.height = pad_h;
    game->right_paddle.y = (game->field_h - pad_h) / 2.0;

    game->ball.base_speed = 34.0;
    game->ball.max_speed = 68.0;
    pong_reset_ball(game, 1);
}

void pong_resize(PongGame *game, int field_w, int field_h) {
    if (!game) return;
    int old_w = game->field_w > 0 ? game->field_w : 1;
    int old_h = game->field_h > 0 ? game->field_h : 1;

    int new_w = clamp_int(field_w, 40, 120);
    int new_h = clamp_int(field_h, 12, 40);
    if (new_w == old_w && new_h == old_h) return;

    double sx = (double)new_w / (double)old_w;
    double sy = (double)new_h / (double)old_h;

    game->field_w = new_w;
    game->field_h = new_h;

    int pad_h = clamp_int(new_h / 4, 3, 6);
    game->left_paddle.height = pad_h;
    game->right_paddle.height = pad_h;
    game->left_paddle.x = 2;
    game->right_paddle.x = new_w - 3;

    game->left_paddle.y = clamp_double(game->left_paddle.y * sy, 0.0, (double)(new_h - pad_h));
    game->right_paddle.y = clamp_double(game->right_paddle.y * sy, 0.0, (double)(new_h - pad_h));

    game->ball.x = clamp_double(game->ball.x * sx, 0.0, (double)(new_w - 1));
    game->ball.y = clamp_double(game->ball.y * sy, 0.0, (double)(new_h - 1));
}

void pong_reset_ball(PongGame *game, int serve_dir) {
    if (!game) return;
    game->ball.x = (game->field_w - 1) / 2.0;
    game->ball.y = (game->field_h - 1) / 2.0;
    game->serve_dir = (serve_dir >= 0) ? 1 : -1;
    game->serve_timer = 0.65;
    launch_ball(game, game->serve_dir);
}

void pong_start_match(PongGame *game, PongMode mode, PongDifficulty diff, int win_score) {
    if (!game) return;
    game->mode = mode;
    game->difficulty = diff;
    game->win_score = clamp_int(win_score, 1, 21);
    game->score_left = 0;
    game->score_right = 0;
    game->winner = 0;
    game->rally_hits = 0;

    game->left_paddle.y = (game->field_h - game->left_paddle.height) / 2.0;
    game->right_paddle.y = (game->field_h - game->right_paddle.height) / 2.0;

    pong_reset_ball(game, 1);
    game->screen = PONG_SCREEN_PLAYING;
}

void pong_move_paddle(PongGame *game, int player_index, double delta_y) {
    if (!game) return;
    PongPaddle *p = (player_index == 0) ? &game->left_paddle : &game->right_paddle;
    double max_y = (double)(game->field_h - p->height);
    if (max_y < 0.0) max_y = 0.0;
    p->y = clamp_double(p->y + delta_y, 0.0, max_y);
}

void pong_toggle_pause(PongGame *game) {
    if (!game) return;
    if (game->screen == PONG_SCREEN_PLAYING) {
        game->screen = PONG_SCREEN_PAUSED;
    } else if (game->screen == PONG_SCREEN_PAUSED) {
        game->screen = PONG_SCREEN_PLAYING;
    }
}

void pong_update_ai(PongGame *game, double dt) {
    if (!game || dt <= 0.0) return;

    double ai_speed = 18.0;
    double deadzone = 0.6;
    if (game->difficulty == PONG_DIFF_EASY) {
        ai_speed = 12.5;
        deadzone = 1.1;
    } else if (game->difficulty == PONG_DIFF_NORMAL) {
        ai_speed = 19.5;
        deadzone = 0.55;
    } else {
        ai_speed = 28.0;
        deadzone = 0.25;
    }

    double center = game->right_paddle.y + (game->right_paddle.height - 1) / 2.0;
    double target_y = (game->field_h - 1) / 2.0;

    if (game->ball.vx > 0.0) {
        target_y = game->ball.y;
        if (game->difficulty == PONG_DIFF_EASY) {
            target_y += sin(game->ball.x * 0.25) * 1.4;
        }
    }

    double diff = target_y - center;
    if (fabs(diff) > deadzone) {
        double step = ai_speed * dt;
        if (fabs(diff) < step) step = fabs(diff);
        pong_move_paddle(game, 1, diff > 0.0 ? step : -step);
    }
}

static void handle_paddle_collision(PongGame *game, const PongPaddle *pad, int is_left, double prev_x) {
    double px = (double)pad->x;
    bool crossed = is_left
        ? (game->ball.vx < 0.0 && prev_x >= px && game->ball.x <= px + 0.5)
        : (game->ball.vx > 0.0 && prev_x <= px && game->ball.x >= px - 0.5);

    if (!crossed) return;

    double top = pad->y - 0.6;
    double bottom = pad->y + (double)(pad->height - 1) + 0.6;
    if (game->ball.y < top || game->ball.y > bottom) return;

    double center = pad->y + (double)(pad->height - 1) / 2.0;
    double half_h = (double)pad->height / 2.0;
    double norm = clamp_double((game->ball.y - center) / half_h, -1.0, 1.0);

    /* Ángulo máximo ~52 grados en espacio vertical escalado para aspecto de celda 2:1 */
    double max_angle = 0.90;
    double angle = norm * max_angle;

    game->rally_hits++;
    game->ball.speed = clamp_double(game->ball.speed * 1.05, game->ball.base_speed, game->ball.max_speed);

    double dir_x = is_left ? 1.0 : -1.0;
    game->ball.vx = dir_x * game->ball.speed * cos(angle);
    game->ball.vy = game->ball.speed * sin(angle) * 0.62;
    if (fabs(game->ball.vy) < 4.0 && fabs(norm) > 0.1) {
        game->ball.vy = (norm > 0.0 ? 1.0 : -1.0) * 4.5;
    }

    game->ball.x = is_left ? (px + 0.6) : (px - 0.6);
}

void pong_step(PongGame *game, const PongInput *input, double dt) {
    if (!game || game->screen != PONG_SCREEN_PLAYING || dt <= 0.0) return;

    const double paddle_speed = 58.0;
    if (input) {
        if (input->p1_dir != 0) {
            pong_move_paddle(game, 0, (double)input->p1_dir * paddle_speed * dt);
        }
        if (game->mode == PONG_MODE_2P && input->p2_dir != 0) {
            pong_move_paddle(game, 1, (double)input->p2_dir * paddle_speed * dt);
        }
    }

    if (game->mode == PONG_MODE_1P) {
        pong_update_ai(game, dt);
    }

    if (game->serve_timer > 0.0) {
        game->serve_timer -= dt;
        if (game->serve_timer < 0.0) game->serve_timer = 0.0;
        return;
    }

    double prev_x = game->ball.x;
    game->ball.x += game->ball.vx * dt;
    game->ball.y += game->ball.vy * dt;

    /* Rebote con bordes superior e inferior */
    if (game->ball.y <= 0.0) {
        game->ball.y = -game->ball.y;
        if (game->ball.vy < 0.0) game->ball.vy = -game->ball.vy;
    } else if (game->ball.y >= (double)(game->field_h - 1)) {
        double limit = (double)(game->field_h - 1);
        game->ball.y = 2.0 * limit - game->ball.y;
        if (game->ball.vy > 0.0) game->ball.vy = -game->ball.vy;
    }

    /* Colisión con paletas */
    handle_paddle_collision(game, &game->left_paddle, 1, prev_x);
    handle_paddle_collision(game, &game->right_paddle, 0, prev_x);

    /* Puntuación */
    if (game->ball.x < 0.0) {
        game->score_right++;
        game->rally_hits = 0;
        if (game->score_right >= game->win_score) {
            game->winner = 2;
            game->screen = PONG_SCREEN_GAMEOVER;
        } else {
            pong_reset_ball(game, 1);
        }
    } else if (game->ball.x > (double)(game->field_w - 1)) {
        game->score_left++;
        game->rally_hits = 0;
        if (game->score_left >= game->win_score) {
            game->winner = 1;
            game->screen = PONG_SCREEN_GAMEOVER;
        } else {
            pong_reset_ball(game, -1);
        }
    }
}
