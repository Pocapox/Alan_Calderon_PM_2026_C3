#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "../src/game.h"

static void test_paddle_bounds(void) {
    PongGame g;
    pong_init(&g, 70, 20);
    pong_start_match(&g, PONG_MODE_2P, PONG_DIFF_NORMAL, 7);

    pong_move_paddle(&g, 0, -500.0);
    assert(g.left_paddle.y == 0.0);

    pong_move_paddle(&g, 0, 500.0);
    assert(g.left_paddle.y == (double)(g.field_h - g.left_paddle.height));

    pong_move_paddle(&g, 1, -500.0);
    assert(g.right_paddle.y == 0.0);

    pong_move_paddle(&g, 1, 500.0);
    assert(g.right_paddle.y == (double)(g.field_h - g.right_paddle.height));
}

static void test_wall_bounce(void) {
    PongGame g;
    pong_init(&g, 70, 20);
    pong_start_match(&g, PONG_MODE_2P, PONG_DIFF_NORMAL, 7);
    g.serve_timer = 0.0;
    g.ball.x = 35.0;
    g.ball.y = 0.2;
    g.ball.vx = 20.0;
    g.ball.vy = -30.0;

    PongInput in = {0, 0};
    pong_step(&g, &in, 0.02);
    assert(g.ball.vy > 0.0);
    assert(g.ball.y >= 0.0);
}

static void test_paddle_bounce_and_angle(void) {
    PongGame g;
    pong_init(&g, 70, 20);
    pong_start_match(&g, PONG_MODE_2P, PONG_DIFF_NORMAL, 7);
    g.serve_timer = 0.0;
    g.left_paddle.y = 8.0;
    g.ball.x = (double)g.left_paddle.x + 0.2;
    g.ball.y = 8.2; /* impacto en borde superior de la paleta */
    g.ball.vx = -34.0;
    g.ball.vy = 0.0;

    PongInput in = {0, 0};
    pong_step(&g, &in, 0.016);
    assert(g.ball.vx > 0.0);
    assert(g.ball.vy < 0.0);
    assert(g.rally_hits == 1);
}

static void test_scoring_and_victory(void) {
    PongGame g;
    pong_init(&g, 70, 20);
    pong_start_match(&g, PONG_MODE_1P, PONG_DIFF_NORMAL, 3);
    g.serve_timer = 0.0;

    PongInput in = {0, 0};
    for (int i = 0; i < 3; i++) {
        g.serve_timer = 0.0;
        g.ball.x = (double)(g.field_w - 1);
        g.ball.y = 10.0;
        g.ball.vx = 50.0;
        g.ball.vy = 0.0;
        g.right_paddle.y = 0.0;
        pong_step(&g, &in, 0.05);
    }

    assert(g.score_left == 3);
    assert(g.winner == 1);
    assert(g.screen == PONG_SCREEN_GAMEOVER);
}

static void test_pause_and_ai(void) {
    PongGame g;
    pong_init(&g, 70, 20);
    pong_start_match(&g, PONG_MODE_1P, PONG_DIFF_HARD, 7);
    g.serve_timer = 0.0;
    g.ball.vx = 30.0;
    g.ball.y = 2.0;
    double before_ai = g.right_paddle.y;

    PongInput in = {0, 0};
    pong_step(&g, &in, 0.1);
    assert(g.right_paddle.y < before_ai);

    double bx = g.ball.x;
    pong_toggle_pause(&g);
    assert(g.screen == PONG_SCREEN_PAUSED);
    pong_step(&g, &in, 0.1);
    assert(fabs(g.ball.x - bx) < 1e-9);
}

int main(void) {
    test_paddle_bounds();
    test_wall_bounce();
    test_paddle_bounce_and_angle();
    test_scoring_and_victory();
    test_pause_and_ai();
    printf("Todos los tests de Ping Pong pasaron correctamente.\n");
    return 0;
}
