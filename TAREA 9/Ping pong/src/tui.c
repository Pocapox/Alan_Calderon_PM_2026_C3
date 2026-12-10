#include "tui.h"

#include <curses.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum {
    PAIR_DEFAULT = 1,
    PAIR_BORDER = 2,
    PAIR_PADDLE_L = 3,
    PAIR_PADDLE_R = 4,
    PAIR_BALL = 5,
    PAIR_NET = 6,
    PAIR_HEADER = 7,
    PAIR_HIGHLIGHT = 8,
    PAIR_ALERT = 9
};

static void compute_field_size(int term_cols, int term_rows, int *out_w, int *out_h) {
    int fw = term_cols - 6;
    int fh = term_rows - 7;
    if (fw > 100) fw = 100;
    if (fw < 40) fw = 40;
    if (fh > 32) fh = 32;
    if (fh < 12) fh = 12;
    *out_w = fw;
    *out_h = fh;
}

bool pong_tui_init(PongTui *tui) {
    if (!tui) return false;
    memset(tui, 0, sizeof(*tui));

    if (initscr() == NULL) {
        return false;
    }

    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(PAIR_DEFAULT, COLOR_WHITE, -1);
        init_pair(PAIR_BORDER, COLOR_CYAN, -1);
        init_pair(PAIR_PADDLE_L, COLOR_GREEN, COLOR_GREEN);
        init_pair(PAIR_PADDLE_R, COLOR_MAGENTA, COLOR_MAGENTA);
        init_pair(PAIR_BALL, COLOR_YELLOW, -1);
        init_pair(PAIR_NET, COLOR_BLUE, -1);
        init_pair(PAIR_HEADER, COLOR_BLACK, COLOR_CYAN);
        init_pair(PAIR_HIGHLIGHT, COLOR_BLACK, COLOR_YELLOW);
        init_pair(PAIR_ALERT, COLOR_WHITE, COLOR_RED);
    }

    getmaxyx(stdscr, tui->term_rows, tui->term_cols);
    tui->too_small = (tui->term_cols < PONG_MIN_COLS || tui->term_rows < PONG_MIN_ROWS);
    tui->initialized = true;
    return true;
}

void pong_tui_shutdown(PongTui *tui) {
    if (tui && tui->initialized) {
        endwin();
        tui->initialized = false;
    }
}

void pong_tui_sync_size(PongTui *tui, PongGame *game) {
    if (!tui || !tui->initialized) return;
    getmaxyx(stdscr, tui->term_rows, tui->term_cols);
    tui->too_small = (tui->term_cols < PONG_MIN_COLS || tui->term_rows < PONG_MIN_ROWS);

    if (!tui->too_small && game) {
        int fw = 0, fh = 0;
        compute_field_size(tui->term_cols, tui->term_rows, &fw, &fh);
        pong_resize(game, fw, fh);
    }
}

static void activate_menu_item(PongGame *game) {
    switch (game->menu_cursor) {
        case 0: pong_start_match(game, PONG_MODE_1P, PONG_DIFF_EASY, 7); break;
        case 1: pong_start_match(game, PONG_MODE_1P, PONG_DIFF_NORMAL, 7); break;
        case 2: pong_start_match(game, PONG_MODE_1P, PONG_DIFF_HARD, 7); break;
        case 3: pong_start_match(game, PONG_MODE_2P, PONG_DIFF_NORMAL, 7); break;
        default: break;
    }
}

PongCommand pong_tui_poll_input(PongTui *tui, PongGame *game, PongInput *input) {
    if (input) {
        input->p1_dir = 0;
        input->p2_dir = 0;
    }
    if (!tui || !game) return PONG_CMD_NONE;

    PongCommand cmd = PONG_CMD_NONE;
    int ch;
    while ((ch = getch()) != ERR) {
        if (ch == KEY_RESIZE) {
            resize_term(0, 0);
            pong_tui_sync_size(tui, game);
            continue;
        }

        if (ch == 'q' || ch == 'Q' || ch == 27) {
            if (game->screen == PONG_SCREEN_MENU || ch != 27) {
                return PONG_CMD_QUIT;
            }
            return PONG_CMD_MENU;
        }

        if (tui->too_small) {
            continue;
        }

        if (game->screen == PONG_SCREEN_MENU) {
            if (ch == KEY_UP || ch == 'w' || ch == 'W') {
                game->menu_cursor = (game->menu_cursor + 4) % 5;
            } else if (ch == KEY_DOWN || ch == 's' || ch == 'S') {
                game->menu_cursor = (game->menu_cursor + 1) % 5;
            } else if (ch == '\n' || ch == '\r' || ch == KEY_ENTER || ch == ' ') {
                if (game->menu_cursor == 4) {
                    return PONG_CMD_QUIT;
                }
                activate_menu_item(game);
            }
        } else if (game->screen == PONG_SCREEN_PLAYING) {
            if (ch == 'w' || ch == 'W') {
                if (input) input->p1_dir = -1;
            } else if (ch == 's' || ch == 'S') {
                if (input) input->p1_dir = 1;
            } else if (ch == KEY_UP || ch == 'i' || ch == 'I') {
                if (game->mode == PONG_MODE_1P) {
                    if (input) input->p1_dir = -1;
                } else if (input) {
                    input->p2_dir = -1;
                }
            } else if (ch == KEY_DOWN || ch == 'k' || ch == 'K') {
                if (game->mode == PONG_MODE_1P) {
                    if (input) input->p1_dir = 1;
                } else if (input) {
                    input->p2_dir = 1;
                }
            } else if (ch == 'p' || ch == 'P' || ch == ' ') {
                cmd = PONG_CMD_TOGGLE_PAUSE;
            } else if (ch == 'r' || ch == 'R') {
                cmd = PONG_CMD_RESTART;
            } else if (ch == 'm' || ch == 'M') {
                cmd = PONG_CMD_MENU;
            }
        } else if (game->screen == PONG_SCREEN_PAUSED) {
            if (ch == 'p' || ch == 'P' || ch == ' ') {
                cmd = PONG_CMD_TOGGLE_PAUSE;
            } else if (ch == 'r' || ch == 'R') {
                cmd = PONG_CMD_RESTART;
            } else if (ch == 'm' || ch == 'M') {
                cmd = PONG_CMD_MENU;
            }
        } else if (game->screen == PONG_SCREEN_GAMEOVER) {
            if (ch == '\n' || ch == '\r' || ch == KEY_ENTER || ch == 'r' || ch == 'R') {
                cmd = PONG_CMD_RESTART;
            } else if (ch == 'm' || ch == 'M') {
                cmd = PONG_CMD_MENU;
            }
        }
    }

    return cmd;
}

static void draw_centered(WINDOW *win, int row, const char *text, int pair, chtype extra_attr) {
    int max_y, max_x;
    getmaxyx(win, max_y, max_x);
    (void)max_y;
    int len = (int)strlen(text);
    int col = (max_x - len) / 2;
    if (col < 1) col = 1;
    if (has_colors() && pair > 0) wattron(win, COLOR_PAIR(pair) | extra_attr);
    else if (extra_attr) wattron(win, extra_attr);
    mvwprintw(win, row, col, "%s", text);
    if (has_colors() && pair > 0) wattroff(win, COLOR_PAIR(pair) | extra_attr);
    else if (extra_attr) wattroff(win, extra_attr);
}

static void render_too_small(const PongTui *tui) {
    erase();
    char msg1[96];
    char msg2[96];
    snprintf(msg1, sizeof(msg1), "Terminal demasiado pequena: %dx%d", tui->term_cols, tui->term_rows);
    snprintf(msg2, sizeof(msg2), "Tamano minimo requerido: %dx%d. Amplie la ventana.", PONG_MIN_COLS, PONG_MIN_ROWS);

    int mid_y = tui->term_rows / 2;
    if (mid_y < 1) mid_y = 1;
    draw_centered(stdscr, mid_y - 1, msg1, PAIR_ALERT, A_BOLD);
    draw_centered(stdscr, mid_y + 1, msg2, PAIR_DEFAULT, 0);
    wnoutrefresh(stdscr);
    doupdate();
}

static void render_menu(const PongTui *tui, const PongGame *game) {
    erase();

    int box_w = 50;
    int box_h = 16;
    int start_x = (tui->term_cols - box_w) / 2;
    int start_y = (tui->term_rows - box_h) / 2;
    if (start_x < 0) start_x = 0;
    if (start_y < 0) start_y = 0;

    WINDOW *menu_win = newwin(box_h, box_w, start_y, start_x);
    if (has_colors()) wattron(menu_win, COLOR_PAIR(PAIR_BORDER));
    box(menu_win, 0, 0);
    if (has_colors()) wattroff(menu_win, COLOR_PAIR(PAIR_BORDER));

    draw_centered(menu_win, 2, "=== PING PONG TUI (C + PDCurses) ===", PAIR_BALL, A_BOLD);
    draw_centered(menu_win, 4, "Seleccione un modo de juego:", PAIR_DEFAULT, 0);

    static const char *options[5] = {
        "1 Jugador vs IA (Facil)",
        "1 Jugador vs IA (Normal)",
        "1 Jugador vs IA (Dificil)",
        "2 Jugadores Local (W/S vs Flechas)",
        "Salir"
    };

    for (int i = 0; i < 5; i++) {
        char line[64];
        snprintf(line, sizeof(line), "%s %s %s",
                 (game->menu_cursor == i) ? ">" : " ",
                 options[i],
                 (game->menu_cursor == i) ? "<" : " ");
        if (game->menu_cursor == i) {
            draw_centered(menu_win, 6 + i, line, PAIR_HIGHLIGHT, A_BOLD);
        } else {
            draw_centered(menu_win, 6 + i, line, PAIR_DEFAULT, 0);
        }
    }

    draw_centered(menu_win, 12, "Flechas/W/S: Mover | Enter: Elegir", PAIR_NET, 0);
    draw_centered(menu_win, 13, "Partidas a 7 puntos | Q: Salir", PAIR_NET, 0);

    wnoutrefresh(stdscr);
    wnoutrefresh(menu_win);
    doupdate();
    delwin(menu_win);
}

static void render_overlay_box(int term_cols, int term_rows, const char *title, const char *subtitle, int title_pair) {
    int w = 44;
    int h = 7;
    int sx = (term_cols - w) / 2;
    int sy = (term_rows - h) / 2;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;

    WINDOW *ov = newwin(h, w, sy, sx);
    if (has_colors()) wattron(ov, COLOR_PAIR(PAIR_BORDER));
    box(ov, 0, 0);
    if (has_colors()) wattroff(ov, COLOR_PAIR(PAIR_BORDER));

    draw_centered(ov, 2, title, title_pair, A_BOLD);
    draw_centered(ov, 4, subtitle, PAIR_DEFAULT, 0);
    wnoutrefresh(ov);
    delwin(ov);
}

void pong_tui_render(const PongTui *tui, const PongGame *game) {
    if (!tui || !tui->initialized || !game) return;

    if (tui->too_small) {
        render_too_small(tui);
        return;
    }

    if (game->screen == PONG_SCREEN_MENU) {
        render_menu(tui, game);
        return;
    }

    erase();

    int win_w = game->field_w + 2;
    int win_h = game->field_h + 2;
    int start_x = (tui->term_cols - win_w) / 2;
    int start_y = (tui->term_rows - (win_h + 4)) / 2 + 2;
    if (start_x < 0) start_x = 0;
    if (start_y < 2) start_y = 2;

    const char *right_label = "J2";
    if (game->mode == PONG_MODE_1P) {
        if (game->difficulty == PONG_DIFF_EASY) right_label = "IA (Facil)";
        else if (game->difficulty == PONG_DIFF_NORMAL) right_label = "IA (Normal)";
        else right_label = "IA (Dificil)";
    }

    char header[128];
    snprintf(header, sizeof(header), "  J1: %d   |   PING PONG TUI (Meta: %d)   |   %s: %d  ",
             game->score_left, game->win_score, right_label, game->score_right);
    draw_centered(stdscr, start_y - 2, header, PAIR_HEADER, A_BOLD);

    WINDOW *court = newwin(win_h, win_w, start_y, start_x);
    if (has_colors()) wattron(court, COLOR_PAIR(PAIR_BORDER));
    box(court, 0, 0);
    if (has_colors()) wattroff(court, COLOR_PAIR(PAIR_BORDER));

    /* Red central punteada */
    int net_x = 1 + game->field_w / 2;
    if (has_colors()) wattron(court, COLOR_PAIR(PAIR_NET));
    for (int y = 0; y < game->field_h; y++) {
        if (y % 2 == 0) {
            mvwaddch(court, 1 + y, net_x, '|');
        }
    }
    if (has_colors()) wattroff(court, COLOR_PAIR(PAIR_NET));

    /* Paleta izquierda */
    int py_l = (int)llround(game->left_paddle.y);
    if (has_colors()) wattron(court, COLOR_PAIR(PAIR_PADDLE_L) | A_BOLD);
    for (int i = 0; i < game->left_paddle.height; i++) {
        int cy = 1 + py_l + i;
        if (cy >= 1 && cy <= game->field_h) {
            mvwaddch(court, cy, 1 + game->left_paddle.x, '#');
        }
    }
    if (has_colors()) wattroff(court, COLOR_PAIR(PAIR_PADDLE_L) | A_BOLD);

    /* Paleta derecha */
    int py_r = (int)llround(game->right_paddle.y);
    if (has_colors()) wattron(court, COLOR_PAIR(PAIR_PADDLE_R) | A_BOLD);
    for (int i = 0; i < game->right_paddle.height; i++) {
        int cy = 1 + py_r + i;
        if (cy >= 1 && cy <= game->field_h) {
            mvwaddch(court, cy, 1 + game->right_paddle.x, '#');
        }
    }
    if (has_colors()) wattroff(court, COLOR_PAIR(PAIR_PADDLE_R) | A_BOLD);

    /* Pelota */
    int bx = (int)llround(game->ball.x);
    int by = (int)llround(game->ball.y);
    if (bx >= 0 && bx < game->field_w && by >= 0 && by < game->field_h) {
        if (has_colors()) wattron(court, COLOR_PAIR(PAIR_BALL) | A_BOLD);
        mvwaddch(court, 1 + by, 1 + bx, 'O');
        if (has_colors()) wattroff(court, COLOR_PAIR(PAIR_BALL) | A_BOLD);
    }

    if (game->serve_timer > 0.0 && game->screen == PONG_SCREEN_PLAYING) {
        draw_centered(court, 1, "SAQUE...", PAIR_BALL, A_BOLD);
    }

    const char *controls = (game->mode == PONG_MODE_1P)
        ? "W/S o Flechas: Mover | P: Pausa | R: Reiniciar | M: Menu | Q: Salir"
        : "J1: W/S | J2: Flechas o I/K | P: Pausa | R: Reiniciar | M: Menu | Q: Salir";
    draw_centered(stdscr, start_y + win_h + 1, controls, PAIR_DEFAULT, 0);

    wnoutrefresh(stdscr);
    wnoutrefresh(court);

    if (game->screen == PONG_SCREEN_PAUSED) {
        render_overlay_box(tui->term_cols, tui->term_rows,
                           "PARTIDA EN PAUSA",
                           "P: Reanudar | R: Reiniciar | M: Menu | Q: Salir",
                           PAIR_BALL);
    } else if (game->screen == PONG_SCREEN_GAMEOVER) {
        char win_msg[64];
        if (game->winner == 1) {
            snprintf(win_msg, sizeof(win_msg), "GANADOR: JUGADOR 1 (%d - %d)", game->score_left, game->score_right);
        } else {
            snprintf(win_msg, sizeof(win_msg), "GANADOR: %s (%d - %d)", right_label, game->score_left, game->score_right);
        }
        render_overlay_box(tui->term_cols, tui->term_rows,
                           win_msg,
                           "Enter/R: Jugar de nuevo | M: Menu | Q: Salir",
                           PAIR_HIGHLIGHT);
    }

    doupdate();
    delwin(court);
}
