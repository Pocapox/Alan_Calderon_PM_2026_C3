#include "tui.h"

#include <curses.h>
#include <stdio.h>
#include <string.h>

enum {
    CP_DEFAULT = 1,
    CP_BORDER = 2,
    CP_HEADER = 3,
    CP_HIGHLIGHT = 4,
    CP_ALERT = 5,
    CP_MUTED = 6,

    /* Casillas con piezas blancas (fg blanco brillante) */
    CP_LIGHT_W = 10,
    CP_DARK_W = 11,
    CP_CURSOR_W = 12,
    CP_SEL_W = 13,
    CP_LEGAL_W = 14,
    CP_CAP_W = 15,
    CP_CHECK_W = 16,
    CP_LAST_W = 17,

    /* Casillas con piezas negras (fg negro) */
    CP_LIGHT_B = 20,
    CP_DARK_B = 21,
    CP_CURSOR_B = 22,
    CP_SEL_B = 23,
    CP_LEGAL_B = 24,
    CP_CAP_B = 25,
    CP_CHECK_B = 26,
    CP_LAST_B = 27
};

static void init_chess_colors(void) {
    if (!has_colors()) return;
    start_color();
    use_default_colors();

    init_pair(CP_DEFAULT, COLOR_WHITE, -1);
    init_pair(CP_BORDER, COLOR_CYAN, -1);
    init_pair(CP_HEADER, COLOR_BLACK, COLOR_CYAN);
    init_pair(CP_HIGHLIGHT, COLOR_BLACK, COLOR_YELLOW);
    init_pair(CP_ALERT, COLOR_WHITE, COLOR_RED);
    init_pair(CP_MUTED, COLOR_CYAN, -1);

    /* Fondo claro = YELLOW (ocre/madera), Fondo oscuro = GREEN (verde torneo) */
    init_pair(CP_LIGHT_W, COLOR_WHITE, COLOR_YELLOW);
    init_pair(CP_DARK_W, COLOR_WHITE, COLOR_GREEN);
    init_pair(CP_CURSOR_W, COLOR_WHITE, COLOR_CYAN);
    init_pair(CP_SEL_W, COLOR_WHITE, COLOR_MAGENTA);
    init_pair(CP_LEGAL_W, COLOR_WHITE, COLOR_BLUE);
    init_pair(CP_CAP_W, COLOR_WHITE, COLOR_RED);
    init_pair(CP_CHECK_W, COLOR_YELLOW, COLOR_RED);
    init_pair(CP_LAST_W, COLOR_WHITE, COLOR_BLUE);

    init_pair(CP_LIGHT_B, COLOR_BLACK, COLOR_YELLOW);
    init_pair(CP_DARK_B, COLOR_BLACK, COLOR_GREEN);
    init_pair(CP_CURSOR_B, COLOR_BLACK, COLOR_CYAN);
    init_pair(CP_SEL_B, COLOR_BLACK, COLOR_MAGENTA);
    init_pair(CP_LEGAL_B, COLOR_BLACK, COLOR_BLUE);
    init_pair(CP_CAP_B, COLOR_BLACK, COLOR_RED);
    init_pair(CP_CHECK_B, COLOR_BLACK, COLOR_RED);
    init_pair(CP_LAST_B, COLOR_BLACK, COLOR_BLUE);
}

bool chess_tui_init(ChessTui *tui) {
    if (!tui) return false;
    memset(tui, 0, sizeof(*tui));

    if (initscr() == NULL) return false;

    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, FALSE);
    timeout(100);
    mousemask(BUTTON1_CLICKED | BUTTON1_PRESSED, NULL);

    init_chess_colors();

    getmaxyx(stdscr, tui->term_rows, tui->term_cols);
    tui->too_small = (tui->term_cols < CHESS_MIN_COLS || tui->term_rows < CHESS_MIN_ROWS);
    tui->screen = CHESS_SCREEN_MENU;
    tui->cursor_row = 6;
    tui->cursor_col = 4;
    tui->use_unicode = false;
    snprintf(tui->status_msg, sizeof(tui->status_msg), "Mueva el cursor y seleccione una pieza.");
    tui->initialized = true;
    return true;
}

void chess_tui_shutdown(ChessTui *tui) {
    if (tui && tui->initialized) {
        endwin();
        tui->initialized = false;
    }
}

void chess_tui_sync_size(ChessTui *tui) {
    if (!tui || !tui->initialized) return;
    getmaxyx(stdscr, tui->term_rows, tui->term_cols);
    tui->too_small = (tui->term_cols < CHESS_MIN_COLS || tui->term_rows < CHESS_MIN_ROWS);
}

void chess_tui_clear_selection(ChessTui *tui) {
    if (!tui) return;
    tui->has_selection = false;
    tui->sel_move_count = 0;
}

static bool is_legal_dest(const ChessTui *tui, int r, int c, const ChessMove **out_move) {
    for (int i = 0; i < tui->sel_move_count; i++) {
        if (tui->sel_moves[i].to_row == r && tui->sel_moves[i].to_col == c) {
            if (out_move) *out_move = &tui->sel_moves[i];
            return true;
        }
    }
    return false;
}

static void draw_centered(WINDOW *win, int row, const char *text, int pair, chtype attr) {
    int my, mx;
    getmaxyx(win, my, mx);
    (void)my;
    int len = (int)strlen(text);
    int col = (mx - len) / 2;
    if (col < 1) col = 1;
    if (has_colors() && pair > 0) wattron(win, COLOR_PAIR(pair) | attr);
    else if (attr) wattron(win, attr);
    mvwprintw(win, row, col, "%s", text);
    if (has_colors() && pair > 0) wattroff(win, COLOR_PAIR(pair) | attr);
    else if (attr) wattroff(win, attr);
}

PieceType chess_tui_prompt_promotion(ChessTui *tui, PieceColor color) {
    (void)color;
    if (!tui || !tui->initialized) return PIECE_QUEEN;

    int w = 42;
    int h = 9;
    int sx = (tui->term_cols - w) / 2;
    int sy = (tui->term_rows - h) / 2;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;

    WINDOW *pop = newwin(h, w, sy, sx);
    if (has_colors()) wattron(pop, COLOR_PAIR(CP_BORDER));
    box(pop, 0, 0);
    if (has_colors()) wattroff(pop, COLOR_PAIR(CP_BORDER));

    draw_centered(pop, 1, "PROMOCION DE PEON", CP_HIGHLIGHT, A_BOLD);
    draw_centered(pop, 3, "Elija la pieza de promocion:", CP_DEFAULT, 0);
    draw_centered(pop, 5, "[1 / Q] Dama     [2 / R] Torre", CP_DEFAULT, A_BOLD);
    draw_centered(pop, 6, "[3 / B] Alfil    [4 / N] Caballo", CP_DEFAULT, A_BOLD);
    wrefresh(pop);

    timeout(-1);
    PieceType chosen = PIECE_QUEEN;
    for (;;) {
        int ch = wgetch(pop);
        if (ch == '1' || ch == 'q' || ch == 'Q' || ch == '\n' || ch == '\r') {
            chosen = PIECE_QUEEN;
            break;
        } else if (ch == '2' || ch == 'r' || ch == 'R') {
            chosen = PIECE_ROOK;
            break;
        } else if (ch == '3' || ch == 'b' || ch == 'B') {
            chosen = PIECE_BISHOP;
            break;
        } else if (ch == '4' || ch == 'n' || ch == 'N') {
            chosen = PIECE_KNIGHT;
            break;
        }
    }
    timeout(100);
    delwin(pop);
    return chosen;
}

static void get_board_layout(const ChessTui *tui, int *out_bx, int *out_by, int *out_sq_w, int *out_sq_h) {
    int sq_w = 5;
    int sq_h = (tui->term_rows >= 29) ? 3 : 2;
    int board_w = 8 * sq_w + 4;
    int board_h = 8 * sq_h + 2;
    int panel_w = 32;
    int total_w = board_w + 2 + panel_w;

    int start_x = (tui->term_cols - total_w) / 2;
    if (start_x < 1) start_x = 1;
    int start_y = (tui->term_rows - (board_h + 3)) / 2 + 2;
    if (start_y < 2) start_y = 2;

    *out_bx = start_x;
    *out_by = start_y;
    *out_sq_w = sq_w;
    *out_sq_h = sq_h;
}

static void select_square(ChessTui *tui, const ChessGame *game, int r, int c) {
    ChessPiece p = game->state.board[r][c];
    if (p.type != PIECE_NONE && p.color == game->state.turn) {
        tui->has_selection = true;
        tui->sel_row = r;
        tui->sel_col = c;
        tui->sel_move_count = chess_legal_moves_from(&game->state, r, c, tui->sel_moves, 64);
        if (tui->sel_move_count == 0) {
            snprintf(tui->status_msg, sizeof(tui->status_msg), "Esa pieza no tiene jugadas legales.");
        } else {
            snprintf(tui->status_msg, sizeof(tui->status_msg), "%d jugada(s) legal(es) desde %c%c.",
                     tui->sel_move_count, (char)('a' + c), (char)('8' - r));
        }
    } else {
        chess_tui_clear_selection(tui);
        snprintf(tui->status_msg, sizeof(tui->status_msg), "Seleccione una pieza de su turno.");
    }
}

static ChessUiEvent try_activate_cursor(ChessTui *tui, ChessGame *game) {
    if (game->status == CHESS_STATUS_CHECKMATE ||
        game->status == CHESS_STATUS_STALEMATE ||
        game->status == CHESS_STATUS_DRAW_50 ||
        game->status == CHESS_STATUS_DRAW_MATERIAL) {
        return CHESS_UI_NONE;
    }

    int r = tui->cursor_row;
    int c = tui->cursor_col;

    if (tui->has_selection) {
        if (r == tui->sel_row && c == tui->sel_col) {
            chess_tui_clear_selection(tui);
            snprintf(tui->status_msg, sizeof(tui->status_msg), "Seleccion cancelada.");
            return CHESS_UI_NONE;
        }

        const ChessMove *legal = NULL;
        if (is_legal_dest(tui, r, c, &legal)) {
            PieceType promo = PIECE_NONE;
            if (chess_is_promotion_move(&game->state, tui->sel_row, tui->sel_col, r, c)) {
                promo = chess_tui_prompt_promotion(tui, (PieceColor)game->state.turn);
            }
            if (chess_make_move_coords(game, tui->sel_row, tui->sel_col, r, c, promo)) {
                chess_tui_clear_selection(tui);
                snprintf(tui->status_msg, sizeof(tui->status_msg), "Jugada: %s",
                         game->history[game->history_count - 1].notation);
                return CHESS_UI_MADE_MOVE;
            }
        }

        ChessPiece clicked = game->state.board[r][c];
        if (clicked.type != PIECE_NONE && clicked.color == game->state.turn) {
            select_square(tui, game, r, c);
            return CHESS_UI_NONE;
        }

        snprintf(tui->status_msg, sizeof(tui->status_msg), "Movimiento ilegal para la pieza elegida.");
        return CHESS_UI_NONE;
    }

    select_square(tui, game, r, c);
    return CHESS_UI_NONE;
}

ChessUiEvent chess_tui_handle_input(ChessTui *tui, ChessGame *game) {
    if (!tui || !game) return CHESS_UI_NONE;

    int ch = getch();
    if (ch == ERR) return CHESS_UI_NONE;

    if (ch == KEY_RESIZE) {
        resize_term(0, 0);
        chess_tui_sync_size(tui);
        return CHESS_UI_NONE;
    }

    if (ch == 'q' || ch == 'Q') {
        return CHESS_UI_QUIT;
    }

    if (tui->too_small) {
        return CHESS_UI_NONE;
    }

    if (tui->screen == CHESS_SCREEN_MENU) {
        if (ch == KEY_UP || ch == 'w' || ch == 'W') {
            tui->menu_cursor = (tui->menu_cursor + 3) % 4;
        } else if (ch == KEY_DOWN || ch == 's' || ch == 'S') {
            tui->menu_cursor = (tui->menu_cursor + 1) % 4;
        } else if (ch == '\n' || ch == '\r' || ch == KEY_ENTER || ch == ' ') {
            if (tui->menu_cursor == 3) return CHESS_UI_QUIT;
            if (tui->menu_cursor == 0) chess_init(game, CHESS_MODE_1P_AI, 2);
            else if (tui->menu_cursor == 1) chess_init(game, CHESS_MODE_1P_AI, 3);
            else chess_init(game, CHESS_MODE_2P, 3);
            chess_tui_clear_selection(tui);
            tui->cursor_row = 6;
            tui->cursor_col = 4;
            tui->screen = CHESS_SCREEN_PLAYING;
            snprintf(tui->status_msg, sizeof(tui->status_msg), "Nueva partida iniciada. Turno: Blancas.");
            return CHESS_UI_NEW_GAME;
        }
        return CHESS_UI_NONE;
    }

    /* En partida */
    if (ch == KEY_UP || ch == 'w' || ch == 'W') {
        if (tui->cursor_row > 0) tui->cursor_row--;
    } else if (ch == KEY_DOWN || ch == 's' || ch == 'S') {
        if (tui->cursor_row < 7) tui->cursor_row++;
    } else if (ch == KEY_LEFT || ch == 'a' || ch == 'A') {
        if (tui->cursor_col > 0) tui->cursor_col--;
    } else if (ch == KEY_RIGHT || ch == 'd' || ch == 'D') {
        if (tui->cursor_col < 7) tui->cursor_col++;
    } else if (ch == 27) {
        chess_tui_clear_selection(tui);
        snprintf(tui->status_msg, sizeof(tui->status_msg), "Seleccion cancelada.");
    } else if (ch == 'g' || ch == 'G') {
        tui->use_unicode = !tui->use_unicode;
        snprintf(tui->status_msg, sizeof(tui->status_msg),
                 tui->use_unicode ? "Modo piezas: Unicode" : "Modo piezas: ASCII");
    } else if (ch == 'z' || ch == 'Z' || ch == 'u' || ch == 'U') {
        return CHESS_UI_UNDO;
    } else if (ch == 'r' || ch == 'R') {
        chess_init(game, game->mode, game->ai_depth);
        chess_tui_clear_selection(tui);
        tui->cursor_row = 6;
        tui->cursor_col = 4;
        snprintf(tui->status_msg, sizeof(tui->status_msg), "Partida reiniciada.");
        return CHESS_UI_NEW_GAME;
    } else if (ch == 'm' || ch == 'M') {
        tui->screen = CHESS_SCREEN_MENU;
        chess_tui_clear_selection(tui);
        return CHESS_UI_MENU;
    } else if (ch == '\n' || ch == '\r' || ch == KEY_ENTER || ch == ' ') {
        return try_activate_cursor(tui, game);
    } else if (ch == KEY_MOUSE) {
        MEVENT ev;
        if (nc_getmouse(&ev) == OK && (ev.bstate & (BUTTON1_CLICKED | BUTTON1_PRESSED))) {
            int bx, by, sq_w, sq_h;
            get_board_layout(tui, &bx, &by, &sq_w, &sq_h);
            int rel_x = ev.x - (bx + 2);
            int rel_y = ev.y - (by + 1);
            if (rel_x >= 0 && rel_x < 8 * sq_w && rel_y >= 0 && rel_y < 8 * sq_h) {
                tui->cursor_col = rel_x / sq_w;
                tui->cursor_row = rel_y / sq_h;
                return try_activate_cursor(tui, game);
            }
        }
    }

    return CHESS_UI_NONE;
}

static void render_too_small(const ChessTui *tui) {
    erase();
    char m1[96], m2[96];
    snprintf(m1, sizeof(m1), "Terminal demasiado pequena: %dx%d", tui->term_cols, tui->term_rows);
    snprintf(m2, sizeof(m2), "Tamano minimo requerido: %dx%d. Amplie la ventana.", CHESS_MIN_COLS, CHESS_MIN_ROWS);
    int mid = tui->term_rows / 2;
    draw_centered(stdscr, mid - 1, m1, CP_ALERT, A_BOLD);
    draw_centered(stdscr, mid + 1, m2, CP_DEFAULT, 0);
    wnoutrefresh(stdscr);
    doupdate();
}

static void render_menu(const ChessTui *tui) {
    erase();
    int bw = 54;
    int bh = 15;
    int sx = (tui->term_cols - bw) / 2;
    int sy = (tui->term_rows - bh) / 2;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;

    WINDOW *mw = newwin(bh, bw, sy, sx);
    if (has_colors()) wattron(mw, COLOR_PAIR(CP_BORDER));
    box(mw, 0, 0);
    if (has_colors()) wattroff(mw, COLOR_PAIR(CP_BORDER));

    draw_centered(mw, 2, "=== AJEDREZ TUI (C + PDCurses) ===", CP_HIGHLIGHT, A_BOLD);
    draw_centered(mw, 4, "Seleccione una modalidad:", CP_DEFAULT, 0);

    static const char *opts[4] = {
        "1 Jugador vs IA (Rapida - Prof. 2)",
        "1 Jugador vs IA (Normal - Prof. 3)",
        "2 Jugadores Local (Blancas vs Negras)",
        "Salir"
    };

    for (int i = 0; i < 4; i++) {
        char line[64];
        snprintf(line, sizeof(line), "%s %s %s",
                 (tui->menu_cursor == i) ? ">" : " ",
                 opts[i],
                 (tui->menu_cursor == i) ? "<" : " ");
        draw_centered(mw, 6 + i, line, (tui->menu_cursor == i) ? CP_HIGHLIGHT : CP_DEFAULT,
                      (tui->menu_cursor == i) ? A_BOLD : 0);
    }

    draw_centered(mw, 11, "Flechas / W-S: Navegar | Enter: Seleccionar", CP_MUTED, 0);
    draw_centered(mw, 12, "Reglas FIDE completas | Q: Salir", CP_MUTED, 0);

    wnoutrefresh(stdscr);
    wnoutrefresh(mw);
    doupdate();
    delwin(mw);
}

static int pick_square_pair(const ChessTui *tui, const ChessGame *game, int r, int c,
                            bool is_cursor, bool is_selected, bool is_legal, bool is_capture,
                            bool is_check_king, bool is_last, PieceColor piece_color) {
    bool is_white_fg = (piece_color == COLOR_WHITE);
    int offset = is_white_fg ? 0 : 10;

    if (is_check_king) return CP_CHECK_W + offset;
    if (is_selected) return CP_SEL_W + offset;
    if (is_cursor) return CP_CURSOR_W + offset;
    if (is_capture) return CP_CAP_W + offset;
    if (is_legal) return CP_LEGAL_W + offset;
    if (is_last) return CP_LAST_W + offset;
    (void)tui;
    (void)game;
    return ((r + c) % 2 == 0) ? (CP_LIGHT_W + offset) : (CP_DARK_W + offset);
}

static const char *status_text(const ChessGame *game) {
    switch (game->status) {
        case CHESS_STATUS_PLAYING: return "En juego";
        case CHESS_STATUS_CHECK: return "JAQUE!";
        case CHESS_STATUS_CHECKMATE: return "JAQUE MATE!";
        case CHESS_STATUS_STALEMATE: return "TABLAS (Ahogado)";
        case CHESS_STATUS_DRAW_50: return "TABLAS (50 jugadas)";
        case CHESS_STATUS_DRAW_MATERIAL: return "TABLAS (Material)";
        default: return "";
    }
}

void chess_tui_render(const ChessTui *tui, const ChessGame *game) {
    if (!tui || !tui->initialized || !game) return;
    if (tui->too_small) {
        render_too_small(tui);
        return;
    }
    if (tui->screen == CHESS_SCREEN_MENU) {
        render_menu(tui);
        return;
    }

    erase();

    int bx, by, sq_w, sq_h;
    get_board_layout(tui, &bx, &by, &sq_w, &sq_h);
    int board_w = 8 * sq_w + 4;
    int board_h = 8 * sq_h + 2;

    char title[96];
    snprintf(title, sizeof(title), "  AJEDREZ TUI  |  %s  |  Jugada #%d  |  Turno: %s  ",
             (game->mode == CHESS_MODE_1P_AI) ? "1P vs IA" : "2 Jugadores",
             game->state.fullmove_number,
             (game->state.turn == COLOR_WHITE) ? "BLANCAS" : "NEGRAS");
    draw_centered(stdscr, by - 2, title, CP_HEADER, A_BOLD);

    /* Coordenadas de columnas arriba y abajo */
    if (has_colors()) attron(COLOR_PAIR(CP_MUTED) | A_BOLD);
    for (int c = 0; c < 8; c++) {
        int cx = bx + 2 + c * sq_w + sq_w / 2;
        mvaddch(by, cx, (chtype)('a' + c));
        mvaddch(by + board_h - 1, cx, (chtype)('a' + c));
    }
    if (has_colors()) attroff(COLOR_PAIR(CP_MUTED) | A_BOLD);

    bool in_check = (game->status == CHESS_STATUS_CHECK || game->status == CHESS_STATUS_CHECKMATE);

    for (int r = 0; r < 8; r++) {
        int sy = by + 1 + r * sq_h;
        int label_y = sy + sq_h / 2;
        if (has_colors()) attron(COLOR_PAIR(CP_MUTED) | A_BOLD);
        mvaddch(label_y, bx, (chtype)('8' - r));
        mvaddch(label_y, bx + board_w - 1, (chtype)('8' - r));
        if (has_colors()) attroff(COLOR_PAIR(CP_MUTED) | A_BOLD);

        for (int c = 0; c < 8; c++) {
            int sx = bx + 2 + c * sq_w;
            ChessPiece p = game->state.board[r][c];
            bool is_cursor = (tui->cursor_row == r && tui->cursor_col == c);
            bool is_sel = (tui->has_selection && tui->sel_row == r && tui->sel_col == c);
            bool is_legal = is_legal_dest(tui, r, c, NULL);
            bool is_cap = is_legal && (p.type != PIECE_NONE ||
                          (tui->has_selection &&
                           game->state.board[tui->sel_row][tui->sel_col].type == PIECE_PAWN &&
                           r == game->state.ep_row && c == game->state.ep_col));
            bool is_king_chk = in_check && p.type == PIECE_KING && p.color == game->state.turn;
            bool is_last = game->state.has_last_move &&
                           ((game->state.last_move.from_row == r && game->state.last_move.from_col == c) ||
                            (game->state.last_move.to_row == r && game->state.last_move.to_col == c));

            int pair = pick_square_pair(tui, game, r, c, is_cursor, is_sel, is_legal, is_cap,
                                        is_king_chk, is_last, (PieceColor)p.color);
            chtype attr = (p.color == COLOR_WHITE) ? A_BOLD : 0;

            if (has_colors()) attron(COLOR_PAIR(pair) | attr);
            for (int dy = 0; dy < sq_h; dy++) {
                mvprintw(sy + dy, sx, "%*s", sq_w, "");
            }

            /* Contenido centrado de la casilla */
            int cy = sy + sq_h / 2;
            if (p.type != PIECE_NONE) {
                if (tui->use_unicode) {
                    const char *sym = chess_piece_unicode(p);
                    if (is_cursor) {
                        mvprintw(cy, sx, "[ %s ]", sym);
                    } else {
                        mvprintw(cy, sx, "  %s  ", sym);
                    }
                } else {
                    char pc = chess_piece_ascii(p);
                    if (is_cursor) {
                        mvprintw(cy, sx, "[ %c ]", pc);
                    } else if (is_sel) {
                        mvprintw(cy, sx, "< %c >", pc);
                    } else {
                        mvprintw(cy, sx, "  %c  ", pc);
                    }
                }
            } else {
                if (is_cursor) {
                    mvprintw(cy, sx, "[ %c ]", is_legal ? '*' : ' ');
                } else if (is_legal) {
                    mvprintw(cy, sx, "  *  ");
                }
            }
            if (has_colors()) wattroff(stdscr, COLOR_PAIR(pair) | attr);
        }
    }

    /* Panel lateral derecho */
    int px = bx + board_w + 2;
    int py = by;
    int pw = 32;
    int ph = board_h;
    if (px + pw <= tui->term_cols) {
        WINDOW *panel = newwin(ph, pw, py, px);
        if (has_colors()) wattron(panel, COLOR_PAIR(CP_BORDER));
        box(panel, 0, 0);
        if (has_colors()) wattroff(panel, COLOR_PAIR(CP_BORDER));

        draw_centered(panel, 1, "ESTADO DE PARTIDA", CP_MUTED, A_BOLD);
        int st_pair = (game->status == CHESS_STATUS_CHECK || game->status == CHESS_STATUS_CHECKMATE)
                      ? CP_ALERT : CP_DEFAULT;
        if (has_colors()) wattron(panel, COLOR_PAIR(st_pair) | A_BOLD);
        mvwprintw(panel, 2, 2, "Estado: %-20s", status_text(game));
        if (has_colors()) wattroff(panel, COLOR_PAIR(st_pair) | A_BOLD);

        mvwprintw(panel, 3, 2, "Turno:  %-20s",
                  (game->state.turn == COLOR_WHITE) ? "Blancas (MAYUS)" : "Negras (minus)");

        /* Piezas capturadas */
        char cap_w[20] = {0}, cap_b[20] = {0};
        int nw = 0, nb = 0;
        for (int i = 0; i < game->history_count; i++) {
            ChessPiece cp = game->history[i].captured_piece;
            if (cp.type == PIECE_NONE) continue;
            if (cp.color == COLOR_WHITE && nw < 16) cap_w[nw++] = chess_piece_ascii(cp);
            else if (cp.color == COLOR_BLACK && nb < 16) cap_b[nb++] = chess_piece_ascii(cp);
        }
        mvwprintw(panel, 5, 2, "Capt. B: %-19s", nb ? cap_b : "-");
        mvwprintw(panel, 6, 2, "Capt. N: %-19s", nw ? cap_w : "-");

        /* Historial reciente */
        if (has_colors()) wattron(panel, COLOR_PAIR(CP_MUTED) | A_BOLD);
        mvwprintw(panel, 8, 2, "Ultimos movimientos:");
        if (has_colors()) wattroff(panel, COLOR_PAIR(CP_MUTED) | A_BOLD);

        int max_lines = ph - 12;
        if (max_lines < 2) max_lines = 2;
        int total_pairs = (game->history_count + 1) / 2;
        int start_pair = (total_pairs > max_lines) ? (total_pairs - max_lines) : 0;
        for (int row_i = 0; row_i < max_lines && (start_pair + row_i) < total_pairs; row_i++) {
            int p_idx = (start_pair + row_i) * 2;
            const char *w_mv = game->history[p_idx].notation;
            const char *b_mv = (p_idx + 1 < game->history_count) ? game->history[p_idx + 1].notation : "";
            mvwprintw(panel, 9 + row_i, 2, "%2d. %-10s %-10s", start_pair + row_i + 1, w_mv, b_mv);
        }

        wnoutrefresh(stdscr);
        wnoutrefresh(panel);
        delwin(panel);
    } else {
        wnoutrefresh(stdscr);
    }

    draw_centered(stdscr, by + board_h, tui->status_msg, CP_HIGHLIGHT, A_BOLD);
    draw_centered(stdscr, by + board_h + 1,
                  "Flechas/WASD: Cursor | Enter/Espacio: Elegir | Z: Deshacer | G: ASCII/Unicode | R: Reiniciar | M: Menu | Q: Salir",
                  CP_DEFAULT, 0);

    doupdate();
}
