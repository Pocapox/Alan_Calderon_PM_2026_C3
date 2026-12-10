#include "chess.h"

#include <stdio.h>
#include <string.h>

PieceColor chess_opponent(PieceColor c) {
    if (c == COLOR_WHITE) return COLOR_BLACK;
    if (c == COLOR_BLACK) return COLOR_WHITE;
    return COLOR_NONE;
}

static bool in_bounds(int r, int c) {
    return r >= 0 && r < 8 && c >= 0 && c < 8;
}

static ChessPiece make_piece(PieceType t, PieceColor c) {
    ChessPiece p;
    p.type = (uint8_t)t;
    p.color = (uint8_t)c;
    return p;
}

void chess_state_init(ChessBoardState *s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));

    static const PieceType back_rank[8] = {
        PIECE_ROOK, PIECE_KNIGHT, PIECE_BISHOP, PIECE_QUEEN,
        PIECE_KING, PIECE_BISHOP, PIECE_KNIGHT, PIECE_ROOK
    };

    for (int c = 0; c < 8; c++) {
        s->board[0][c] = make_piece(back_rank[c], COLOR_BLACK);
        s->board[1][c] = make_piece(PIECE_PAWN, COLOR_BLACK);
        s->board[6][c] = make_piece(PIECE_PAWN, COLOR_WHITE);
        s->board[7][c] = make_piece(back_rank[c], COLOR_WHITE);
    }

    s->turn = COLOR_WHITE;
    s->castling = CASTLE_WK | CASTLE_WQ | CASTLE_BK | CASTLE_BQ;
    s->ep_row = -1;
    s->ep_col = -1;
    s->halfmove_clock = 0;
    s->fullmove_number = 1;
    s->has_last_move = false;
}

void chess_init(ChessGame *game, ChessMode mode, int ai_depth) {
    if (!game) return;
    memset(game, 0, sizeof(*game));
    chess_state_init(&game->state);
    game->mode = mode;
    game->ai_depth = (ai_depth >= 1 && ai_depth <= 4) ? ai_depth : 3;
    game->history_count = 0;
    game->status = CHESS_STATUS_PLAYING;
}

bool chess_is_square_attacked(const ChessBoardState *s, int row, int col, PieceColor by_color) {
    if (!s || !in_bounds(row, col) || by_color == COLOR_NONE) return false;

    /* Ataque de peón */
    int pawn_src_row = (by_color == COLOR_WHITE) ? (row + 1) : (row - 1);
    if (in_bounds(pawn_src_row, col - 1)) {
        ChessPiece p = s->board[pawn_src_row][col - 1];
        if (p.color == by_color && p.type == PIECE_PAWN) return true;
    }
    if (in_bounds(pawn_src_row, col + 1)) {
        ChessPiece p = s->board[pawn_src_row][col + 1];
        if (p.color == by_color && p.type == PIECE_PAWN) return true;
    }

    /* Ataque de caballo */
    static const int kn_dr[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
    static const int kn_dc[8] = {-1, 1, -2, 2, -2, 2, -1, 1};
    for (int i = 0; i < 8; i++) {
        int r = row + kn_dr[i];
        int c = col + kn_dc[i];
        if (in_bounds(r, c)) {
            ChessPiece p = s->board[r][c];
            if (p.color == by_color && p.type == PIECE_KNIGHT) return true;
        }
    }

    /* Ataque de rey */
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int r = row + dr;
            int c = col + dc;
            if (in_bounds(r, c)) {
                ChessPiece p = s->board[r][c];
                if (p.color == by_color && p.type == PIECE_KING) return true;
            }
        }
    }

    /* Rayos ortogonales: torre o dama */
    static const int orth_dr[4] = {-1, 1, 0, 0};
    static const int orth_dc[4] = {0, 0, -1, 1};
    for (int d = 0; d < 4; d++) {
        int r = row + orth_dr[d];
        int c = col + orth_dc[d];
        while (in_bounds(r, c)) {
            ChessPiece p = s->board[r][c];
            if (p.type != PIECE_NONE) {
                if (p.color == by_color && (p.type == PIECE_ROOK || p.type == PIECE_QUEEN)) {
                    return true;
                }
                break;
            }
            r += orth_dr[d];
            c += orth_dc[d];
        }
    }

    /* Rayos diagonales: alfil o dama */
    static const int diag_dr[4] = {-1, -1, 1, 1};
    static const int diag_dc[4] = {-1, 1, -1, 1};
    for (int d = 0; d < 4; d++) {
        int r = row + diag_dr[d];
        int c = col + diag_dc[d];
        while (in_bounds(r, c)) {
            ChessPiece p = s->board[r][c];
            if (p.type != PIECE_NONE) {
                if (p.color == by_color && (p.type == PIECE_BISHOP || p.type == PIECE_QUEEN)) {
                    return true;
                }
                break;
            }
            r += diag_dr[d];
            c += diag_dc[d];
        }
    }

    return false;
}

bool chess_is_in_check(const ChessBoardState *s, PieceColor color) {
    if (!s || color == COLOR_NONE) return false;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            ChessPiece p = s->board[r][c];
            if (p.color == color && p.type == PIECE_KING) {
                return chess_is_square_attacked(s, r, c, chess_opponent(color));
            }
        }
    }
    return false;
}

static void push_move(ChessMove *list, int *count, int max_moves,
                      int fr, int fc, int tr, int tc, PieceType promo, uint8_t flags) {
    if (*count >= max_moves) return;
    ChessMove m;
    m.from_row = (int8_t)fr;
    m.from_col = (int8_t)fc;
    m.to_row = (int8_t)tr;
    m.to_col = (int8_t)tc;
    m.promo = (uint8_t)promo;
    m.flags = flags;
    list[*count] = m;
    (*count)++;
}

static void add_pawn_move_with_promos(ChessMove *list, int *count, int max_moves,
                                      int fr, int fc, int tr, int tc, uint8_t flags) {
    if (tr == 0 || tr == 7) {
        push_move(list, count, max_moves, fr, fc, tr, tc, PIECE_QUEEN, flags);
        push_move(list, count, max_moves, fr, fc, tr, tc, PIECE_ROOK, flags);
        push_move(list, count, max_moves, fr, fc, tr, tc, PIECE_BISHOP, flags);
        push_move(list, count, max_moves, fr, fc, tr, tc, PIECE_KNIGHT, flags);
    } else {
        push_move(list, count, max_moves, fr, fc, tr, tc, PIECE_NONE, flags);
    }
}

static int generate_pseudo_moves_for_square(const ChessBoardState *s, int r, int c,
                                            ChessMove *out, int max_moves) {
    int count = 0;
    ChessPiece p = s->board[r][c];
    if (p.type == PIECE_NONE || p.color != s->turn) return 0;

    PieceColor opp = chess_opponent((PieceColor)p.color);

    if (p.type == PIECE_PAWN) {
        int dir = (p.color == COLOR_WHITE) ? -1 : 1;
        int start_row = (p.color == COLOR_WHITE) ? 6 : 1;

        int r1 = r + dir;
        if (in_bounds(r1, c) && s->board[r1][c].type == PIECE_NONE) {
            add_pawn_move_with_promos(out, &count, max_moves, r, c, r1, c, 0);
            int r2 = r + 2 * dir;
            if (r == start_row && in_bounds(r2, c) && s->board[r2][c].type == PIECE_NONE) {
                push_move(out, &count, max_moves, r, c, r2, c, PIECE_NONE, 0);
            }
        }

        for (int dc = -1; dc <= 1; dc += 2) {
            int tc = c + dc;
            if (!in_bounds(r1, tc)) continue;
            ChessPiece target = s->board[r1][tc];
            if (target.type != PIECE_NONE && target.color == opp) {
                add_pawn_move_with_promos(out, &count, max_moves, r, c, r1, tc, MOVE_FLAG_CAPTURE);
            } else if (r1 == s->ep_row && tc == s->ep_col) {
                push_move(out, &count, max_moves, r, c, r1, tc, PIECE_NONE, MOVE_FLAG_CAPTURE | MOVE_FLAG_EP);
            }
        }
    } else if (p.type == PIECE_KNIGHT) {
        static const int dr[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
        static const int dc[8] = {-1, 1, -2, 2, -2, 2, -1, 1};
        for (int i = 0; i < 8; i++) {
            int tr = r + dr[i], tc = c + dc[i];
            if (!in_bounds(tr, tc)) continue;
            ChessPiece t = s->board[tr][tc];
            if (t.type == PIECE_NONE) {
                push_move(out, &count, max_moves, r, c, tr, tc, PIECE_NONE, 0);
            } else if (t.color == opp) {
                push_move(out, &count, max_moves, r, c, tr, tc, PIECE_NONE, MOVE_FLAG_CAPTURE);
            }
        }
    } else if (p.type == PIECE_BISHOP || p.type == PIECE_ROOK || p.type == PIECE_QUEEN) {
        static const int dirs[8][2] = {
            {-1, 0}, {1, 0}, {0, -1}, {0, 1},
            {-1, -1}, {-1, 1}, {1, -1}, {1, 1}
        };
        int start_d = (p.type == PIECE_BISHOP) ? 4 : 0;
        int end_d = (p.type == PIECE_ROOK) ? 4 : 8;
        for (int d = start_d; d < end_d; d++) {
            int tr = r + dirs[d][0];
            int tc = c + dirs[d][1];
            while (in_bounds(tr, tc)) {
                ChessPiece t = s->board[tr][tc];
                if (t.type == PIECE_NONE) {
                    push_move(out, &count, max_moves, r, c, tr, tc, PIECE_NONE, 0);
                } else {
                    if (t.color == opp) {
                        push_move(out, &count, max_moves, r, c, tr, tc, PIECE_NONE, MOVE_FLAG_CAPTURE);
                    }
                    break;
                }
                tr += dirs[d][0];
                tc += dirs[d][1];
            }
        }
    } else if (p.type == PIECE_KING) {
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;
                int tr = r + dr, tc = c + dc;
                if (!in_bounds(tr, tc)) continue;
                ChessPiece t = s->board[tr][tc];
                if (t.type == PIECE_NONE) {
                    push_move(out, &count, max_moves, r, c, tr, tc, PIECE_NONE, 0);
                } else if (t.color == opp) {
                    push_move(out, &count, max_moves, r, c, tr, tc, PIECE_NONE, MOVE_FLAG_CAPTURE);
                }
            }
        }

        /* Enroque */
        int home_row = (p.color == COLOR_WHITE) ? 7 : 0;
        if (r == home_row && c == 4 && !chess_is_square_attacked(s, home_row, 4, opp)) {
            uint8_t k_right = (p.color == COLOR_WHITE) ? CASTLE_WK : CASTLE_BK;
            uint8_t q_right = (p.color == COLOR_WHITE) ? CASTLE_WQ : CASTLE_BQ;

            if ((s->castling & k_right) &&
                s->board[home_row][5].type == PIECE_NONE &&
                s->board[home_row][6].type == PIECE_NONE &&
                s->board[home_row][7].type == PIECE_ROOK &&
                s->board[home_row][7].color == p.color &&
                !chess_is_square_attacked(s, home_row, 5, opp) &&
                !chess_is_square_attacked(s, home_row, 6, opp)) {
                push_move(out, &count, max_moves, home_row, 4, home_row, 6, PIECE_NONE, MOVE_FLAG_CASTLE);
            }

            if ((s->castling & q_right) &&
                s->board[home_row][3].type == PIECE_NONE &&
                s->board[home_row][2].type == PIECE_NONE &&
                s->board[home_row][1].type == PIECE_NONE &&
                s->board[home_row][0].type == PIECE_ROOK &&
                s->board[home_row][0].color == p.color &&
                !chess_is_square_attacked(s, home_row, 3, opp) &&
                !chess_is_square_attacked(s, home_row, 2, opp)) {
                push_move(out, &count, max_moves, home_row, 4, home_row, 2, PIECE_NONE, MOVE_FLAG_CASTLE);
            }
        }
    }

    return count;
}

bool chess_apply_move_state(ChessBoardState *s, const ChessMove *m, ChessPiece *out_captured) {
    if (!s || !m) return false;
    if (!in_bounds(m->from_row, m->from_col) || !in_bounds(m->to_row, m->to_col)) return false;

    ChessPiece moving = s->board[m->from_row][m->from_col];
    if (moving.type == PIECE_NONE || moving.color != s->turn) return false;

    ChessPiece captured = s->board[m->to_row][m->to_col];

    /* Captura al paso */
    if ((m->flags & MOVE_FLAG_EP) ||
        (moving.type == PIECE_PAWN && m->to_row == s->ep_row && m->to_col == s->ep_col &&
         m->from_col != m->to_col && captured.type == PIECE_NONE)) {
        captured = s->board[m->from_row][m->to_col];
        s->board[m->from_row][m->to_col] = make_piece(PIECE_NONE, COLOR_NONE);
    }

    if (out_captured) *out_captured = captured;

    /* Mover pieza */
    s->board[m->to_row][m->to_col] = moving;
    s->board[m->from_row][m->from_col] = make_piece(PIECE_NONE, COLOR_NONE);

    /* Promoción */
    if (moving.type == PIECE_PAWN && (m->to_row == 0 || m->to_row == 7)) {
        PieceType pt = (m->promo >= PIECE_KNIGHT && m->promo <= PIECE_QUEEN)
                       ? (PieceType)m->promo : PIECE_QUEEN;
        s->board[m->to_row][m->to_col].type = (uint8_t)pt;
    }

    /* Enroque: mover torre */
    if (moving.type == PIECE_KING && (m->to_col - m->from_col == 2)) {
        s->board[m->to_row][5] = s->board[m->to_row][7];
        s->board[m->to_row][7] = make_piece(PIECE_NONE, COLOR_NONE);
    } else if (moving.type == PIECE_KING && (m->from_col - m->to_col == 2)) {
        s->board[m->to_row][3] = s->board[m->to_row][0];
        s->board[m->to_row][0] = make_piece(PIECE_NONE, COLOR_NONE);
    }

    /* Actualizar derechos de enroque */
    if (moving.type == PIECE_KING) {
        if (moving.color == COLOR_WHITE) s->castling &= (uint8_t)~(CASTLE_WK | CASTLE_WQ);
        else s->castling &= (uint8_t)~(CASTLE_BK | CASTLE_BQ);
    }
    if (m->from_row == 7 && m->from_col == 7) s->castling &= (uint8_t)~CASTLE_WK;
    if (m->from_row == 7 && m->from_col == 0) s->castling &= (uint8_t)~CASTLE_WQ;
    if (m->from_row == 0 && m->from_col == 7) s->castling &= (uint8_t)~CASTLE_BK;
    if (m->from_row == 0 && m->from_col == 0) s->castling &= (uint8_t)~CASTLE_BQ;
    if (m->to_row == 7 && m->to_col == 7) s->castling &= (uint8_t)~CASTLE_WK;
    if (m->to_row == 7 && m->to_col == 0) s->castling &= (uint8_t)~CASTLE_WQ;
    if (m->to_row == 0 && m->to_col == 7) s->castling &= (uint8_t)~CASTLE_BK;
    if (m->to_row == 0 && m->to_col == 0) s->castling &= (uint8_t)~CASTLE_BQ;

    /* Actualizar objetivo de en passant */
    if (moving.type == PIECE_PAWN && (m->to_row - m->from_row == 2 || m->from_row - m->to_row == 2)) {
        s->ep_row = (int8_t)((m->from_row + m->to_row) / 2);
        s->ep_col = m->from_col;
    } else {
        s->ep_row = -1;
        s->ep_col = -1;
    }

    /* Reloj de 50 movimientos y contador de jugadas */
    if (moving.type == PIECE_PAWN || captured.type != PIECE_NONE) {
        s->halfmove_clock = 0;
    } else {
        s->halfmove_clock++;
    }

    if (s->turn == COLOR_BLACK) {
        s->fullmove_number++;
    }

    s->turn = (uint8_t)chess_opponent((PieceColor)s->turn);
    s->has_last_move = true;
    s->last_move = *m;
    return true;
}

int chess_legal_moves_from(const ChessBoardState *s, int row, int col, ChessMove *out_moves, int max_moves) {
    if (!s || !in_bounds(row, col) || !out_moves || max_moves <= 0) return 0;

    ChessMove pseudo[64];
    int n_pseudo = generate_pseudo_moves_for_square(s, row, col, pseudo, 64);
    int legal_count = 0;
    PieceColor mover = (PieceColor)s->turn;

    for (int i = 0; i < n_pseudo && legal_count < max_moves; i++) {
        ChessBoardState copy = *s;
        if (chess_apply_move_state(&copy, &pseudo[i], NULL)) {
            if (!chess_is_in_check(&copy, mover)) {
                out_moves[legal_count++] = pseudo[i];
            }
        }
    }
    return legal_count;
}

int chess_generate_legal_moves(const ChessBoardState *s, ChessMove *out_moves, int max_moves) {
    if (!s || !out_moves || max_moves <= 0) return 0;
    int total = 0;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (s->board[r][c].color == s->turn) {
                int added = chess_legal_moves_from(s, r, c, out_moves + total, max_moves - total);
                total += added;
                if (total >= max_moves) return total;
            }
        }
    }
    return total;
}

bool chess_is_promotion_move(const ChessBoardState *s, int fr, int fc, int tr, int tc) {
    if (!s || !in_bounds(fr, fc) || !in_bounds(tr, tc)) return false;
    ChessPiece p = s->board[fr][fc];
    if (p.type != PIECE_PAWN || p.color != s->turn) return false;
    return (p.color == COLOR_WHITE && tr == 0) || (p.color == COLOR_BLACK && tr == 7);
}

static bool has_insufficient_material(const ChessBoardState *s) {
    int knights = 0;
    int bishops = 0;
    int bishop_sq_color = -1;

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            ChessPiece p = s->board[r][c];
            if (p.type == PIECE_NONE || p.type == PIECE_KING) continue;
            if (p.type == PIECE_PAWN || p.type == PIECE_ROOK || p.type == PIECE_QUEEN) return false;
            if (p.type == PIECE_KNIGHT) knights++;
            if (p.type == PIECE_BISHOP) {
                bishops++;
                int sq = (r + c) & 1;
                if (bishop_sq_color == -1) bishop_sq_color = sq;
                else if (bishop_sq_color != sq) return false;
            }
        }
    }

    if (knights == 0 && bishops == 0) return true;
    if (knights == 1 && bishops == 0) return true;
    if (knights == 0 && bishops >= 1) return true;
    return false;
}

ChessStatus chess_evaluate_status(const ChessBoardState *s) {
    if (!s) return CHESS_STATUS_PLAYING;
    ChessMove legal[CHESS_MAX_MOVES];
    int n_legal = chess_generate_legal_moves(s, legal, CHESS_MAX_MOVES);
    bool in_check = chess_is_in_check(s, (PieceColor)s->turn);

    if (n_legal == 0) {
        return in_check ? CHESS_STATUS_CHECKMATE : CHESS_STATUS_STALEMATE;
    }
    if (s->halfmove_clock >= 100) {
        return CHESS_STATUS_DRAW_50;
    }
    if (has_insufficient_material(s)) {
        return CHESS_STATUS_DRAW_MATERIAL;
    }
    return in_check ? CHESS_STATUS_CHECK : CHESS_STATUS_PLAYING;
}

void chess_update_status(ChessGame *game) {
    if (!game) return;
    game->status = chess_evaluate_status(&game->state);
}

char chess_piece_ascii(ChessPiece p) {
    if (p.type == PIECE_NONE) return '.';
    char ch = '?';
    switch (p.type) {
        case PIECE_PAWN: ch = 'P'; break;
        case PIECE_KNIGHT: ch = 'N'; break;
        case PIECE_BISHOP: ch = 'B'; break;
        case PIECE_ROOK: ch = 'R'; break;
        case PIECE_QUEEN: ch = 'Q'; break;
        case PIECE_KING: ch = 'K'; break;
        default: ch = '?'; break;
    }
    if (p.color == COLOR_BLACK) {
        ch = (char)(ch + ('a' - 'A'));
    }
    return ch;
}

const char *chess_piece_unicode(ChessPiece p) {
    if (p.type == PIECE_NONE) return " ";
    if (p.color == COLOR_WHITE) {
        switch (p.type) {
            case PIECE_KING: return "\xE2\x99\x94";   /* ♔ */
            case PIECE_QUEEN: return "\xE2\x99\x95";  /* ♕ */
            case PIECE_ROOK: return "\xE2\x99\x96";   /* ♖ */
            case PIECE_BISHOP: return "\xE2\x99\x97"; /* ♗ */
            case PIECE_KNIGHT: return "\xE2\x99\x98"; /* ♘ */
            case PIECE_PAWN: return "\xE2\x99\x99";   /* ♙ */
            default: return "?";
        }
    } else {
        switch (p.type) {
            case PIECE_KING: return "\xE2\x99\x9A";   /* ♚ */
            case PIECE_QUEEN: return "\xE2\x99\x9B";  /* ♛ */
            case PIECE_ROOK: return "\xE2\x99\x9C";   /* ♜ */
            case PIECE_BISHOP: return "\xE2\x99\x9D"; /* ♝ */
            case PIECE_KNIGHT: return "\xE2\x99\x9E"; /* ♞ */
            case PIECE_PAWN: return "\xE2\x99\x9F";   /* ♟ */
            default: return "?";
        }
    }
}

void chess_format_move_notation(const ChessBoardState *before, const ChessBoardState *after,
                                const ChessMove *m, ChessStatus after_status, char *buf, int buf_sz) {
    (void)after;
    if (!buf || buf_sz <= 0 || !before || !m) return;

    ChessPiece p = before->board[m->from_row][m->from_col];
    char suffix = '\0';
    if (after_status == CHESS_STATUS_CHECKMATE) suffix = '#';
    else if (after_status == CHESS_STATUS_CHECK) suffix = '+';

    if ((m->flags & MOVE_FLAG_CASTLE) || (p.type == PIECE_KING && (m->to_col - m->from_col == 2 || m->from_col - m->to_col == 2))) {
        const char *base = (m->to_col > m->from_col) ? "O-O" : "O-O-O";
        if (suffix) snprintf(buf, (size_t)buf_sz, "%s%c", base, suffix);
        else snprintf(buf, (size_t)buf_sz, "%s", base);
        return;
    }

    char prefix[2] = {0, 0};
    if (p.type != PIECE_PAWN) {
        switch (p.type) {
            case PIECE_KNIGHT: prefix[0] = 'N'; break;
            case PIECE_BISHOP: prefix[0] = 'B'; break;
            case PIECE_ROOK: prefix[0] = 'R'; break;
            case PIECE_QUEEN: prefix[0] = 'Q'; break;
            case PIECE_KING: prefix[0] = 'K'; break;
            default: break;
        }
    }

    char sep = (m->flags & MOVE_FLAG_CAPTURE) ? 'x' : '-';
    char ffile = (char)('a' + m->from_col);
    char frank = (char)('8' - m->from_row);
    char tfile = (char)('a' + m->to_col);
    char trank = (char)('8' - m->to_row);

    char promo_str[3] = {0, 0, 0};
    if (m->promo != PIECE_NONE) {
        promo_str[0] = '=';
        switch (m->promo) {
            case PIECE_QUEEN: promo_str[1] = 'Q'; break;
            case PIECE_ROOK: promo_str[1] = 'R'; break;
            case PIECE_BISHOP: promo_str[1] = 'B'; break;
            case PIECE_KNIGHT: promo_str[1] = 'N'; break;
            default: promo_str[1] = 'Q'; break;
        }
    }

    char suf_str[2] = {suffix, 0};
    snprintf(buf, (size_t)buf_sz, "%s%c%c%c%c%c%s%s",
             prefix, ffile, frank, sep, tfile, trank, promo_str, suf_str);
}

bool chess_make_move(ChessGame *game, const ChessMove *m) {
    if (!game || !m) return false;

    ChessMove legal[64];
    int n_legal = chess_legal_moves_from(&game->state, m->from_row, m->from_col, legal, 64);

    const ChessMove *matched = NULL;
    for (int i = 0; i < n_legal; i++) {
        if (legal[i].to_row == m->to_row && legal[i].to_col == m->to_col) {
            if (legal[i].promo == PIECE_NONE || legal[i].promo == m->promo ||
                (m->promo == PIECE_NONE && legal[i].promo == PIECE_QUEEN)) {
                matched = &legal[i];
                break;
            }
        }
    }
    if (!matched) return false;

    ChessBoardState before = game->state;
    ChessPiece cap = make_piece(PIECE_NONE, COLOR_NONE);
    if (!chess_apply_move_state(&game->state, matched, &cap)) return false;

    chess_update_status(game);

    if (game->history_count < CHESS_MAX_HISTORY) {
        ChessHistoryEntry *entry = &game->history[game->history_count++];
        entry->prev_state = before;
        entry->move = *matched;
        entry->captured_piece = cap;
        chess_format_move_notation(&before, &game->state, matched, game->status,
                                   entry->notation, (int)sizeof(entry->notation));
    }

    return true;
}

bool chess_make_move_coords(ChessGame *game, int fr, int fc, int tr, int tc, PieceType promo) {
    ChessMove m;
    m.from_row = (int8_t)fr;
    m.from_col = (int8_t)fc;
    m.to_row = (int8_t)tr;
    m.to_col = (int8_t)tc;
    m.promo = (uint8_t)promo;
    m.flags = 0;
    return chess_make_move(game, &m);
}

bool chess_undo_move(ChessGame *game) {
    if (!game || game->history_count <= 0) return false;
    game->history_count--;
    game->state = game->history[game->history_count].prev_state;
    chess_update_status(game);
    return true;
}
