#include "ai.h"

#include <stddef.h>

static int piece_value(PieceType t) {
    switch (t) {
        case PIECE_PAWN: return 100;
        case PIECE_KNIGHT: return 320;
        case PIECE_BISHOP: return 330;
        case PIECE_ROOK: return 500;
        case PIECE_QUEEN: return 900;
        case PIECE_KING: return 20000;
        default: return 0;
    }
}

static const int PST_PAWN[8][8] = {
    { 0,  0,  0,  0,  0,  0,  0,  0},
    {50, 50, 50, 50, 50, 50, 50, 50},
    {10, 10, 20, 30, 30, 20, 10, 10},
    { 5,  5, 10, 25, 25, 10,  5,  5},
    { 0,  0,  0, 22, 22,  0,  0,  0},
    { 5, -5,-10,  0,  0,-10, -5,  5},
    { 5, 10, 10,-20,-20, 10, 10,  5},
    { 0,  0,  0,  0,  0,  0,  0,  0}
};

static const int PST_KNIGHT[8][8] = {
    {-50,-40,-30,-30,-30,-30,-40,-50},
    {-40,-20,  0,  0,  0,  0,-20,-40},
    {-30,  0, 10, 15, 15, 10,  0,-30},
    {-30,  5, 15, 20, 20, 15,  5,-30},
    {-30,  0, 15, 20, 20, 15,  0,-30},
    {-30,  5, 10, 15, 15, 10,  5,-30},
    {-40,-20,  0,  5,  5,  0,-20,-40},
    {-50,-40,-30,-30,-30,-30,-40,-50}
};

static const int PST_BISHOP[8][8] = {
    {-20,-10,-10,-10,-10,-10,-10,-20},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-10,  0,  5, 10, 10,  5,  0,-10},
    {-10,  5,  5, 10, 10,  5,  5,-10},
    {-10,  0, 10, 10, 10, 10,  0,-10},
    {-10, 10, 10, 10, 10, 10, 10,-10},
    {-10,  5,  0,  0,  0,  0,  5,-10},
    {-20,-10,-10,-10,-10,-10,-10,-20}
};

static const int PST_KING[8][8] = {
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-20,-30,-30,-40,-40,-30,-30,-20},
    {-10,-20,-20,-20,-20,-20,-20,-10},
    { 20, 20,  0,  0,  0,  0, 20, 20},
    { 20, 30, 10,  0,  0, 10, 30, 20}
};

static int evaluate_board(const ChessBoardState *s) {
    int score_white = 0;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            ChessPiece p = s->board[r][c];
            if (p.type == PIECE_NONE) continue;
            int pr = (p.color == COLOR_WHITE) ? r : (7 - r);
            int val = piece_value((PieceType)p.type);
            int pst = 0;
            switch (p.type) {
                case PIECE_PAWN: pst = PST_PAWN[pr][c]; break;
                case PIECE_KNIGHT: pst = PST_KNIGHT[pr][c]; break;
                case PIECE_BISHOP: pst = PST_BISHOP[pr][c]; break;
                case PIECE_KING: pst = PST_KING[pr][c]; break;
                case PIECE_ROOK: pst = (pr == 1) ? 10 : 0; break;
                case PIECE_QUEEN: pst = (r >= 2 && r <= 5 && c >= 2 && c <= 5) ? 5 : 0; break;
                default: break;
            }
            if (p.color == COLOR_WHITE) score_white += (val + pst);
            else score_white -= (val + pst);
        }
    }
    return (s->turn == COLOR_WHITE) ? score_white : -score_white;
}

static int score_move_order(const ChessBoardState *s, const ChessMove *m) {
    int sc = 0;
    ChessPiece attacker = s->board[m->from_row][m->from_col];
    ChessPiece victim = s->board[m->to_row][m->to_col];
    if (m->flags & MOVE_FLAG_CAPTURE) {
        int v = (victim.type != PIECE_NONE) ? piece_value((PieceType)victim.type) : 100;
        sc += 10000 + v * 10 - piece_value((PieceType)attacker.type);
    }
    if (m->promo != PIECE_NONE) {
        sc += 5000 + piece_value((PieceType)m->promo);
    }
    if (m->flags & MOVE_FLAG_CASTLE) {
        sc += 400;
    }
    return sc;
}

static void sort_moves(const ChessBoardState *s, ChessMove *moves, int n) {
    int scores[CHESS_MAX_MOVES];
    for (int i = 0; i < n; i++) {
        scores[i] = score_move_order(s, &moves[i]);
    }
    for (int i = 1; i < n; i++) {
        ChessMove km = moves[i];
        int ks = scores[i];
        int j = i - 1;
        while (j >= 0 && scores[j] < ks) {
            moves[j + 1] = moves[j];
            scores[j + 1] = scores[j];
            j--;
        }
        moves[j + 1] = km;
        scores[j + 1] = ks;
    }
}

static int negamax(const ChessBoardState *s, int depth, int ply, int alpha, int beta) {
    ChessMove moves[CHESS_MAX_MOVES];
    int n = chess_generate_legal_moves(s, moves, CHESS_MAX_MOVES);

    if (n == 0) {
        if (chess_is_in_check(s, (PieceColor)s->turn)) {
            return -30000 + ply;
        }
        return 0;
    }

    if (s->halfmove_clock >= 100) {
        return 0;
    }

    if (depth <= 0) {
        return evaluate_board(s);
    }

    sort_moves(s, moves, n);

    int best = -40000;
    for (int i = 0; i < n; i++) {
        ChessBoardState next = *s;
        chess_apply_move_state(&next, &moves[i], NULL);
        int val = -negamax(&next, depth - 1, ply + 1, -beta, -alpha);
        if (val > best) best = val;
        if (val > alpha) alpha = val;
        if (alpha >= beta) break;
    }
    return best;
}

bool chess_ai_choose_move(const ChessBoardState *state, int depth, ChessMove *out_move) {
    if (!state || !out_move) return false;
    if (depth < 1) depth = 1;
    if (depth > 4) depth = 4;

    ChessMove moves[CHESS_MAX_MOVES];
    int n = chess_generate_legal_moves(state, moves, CHESS_MAX_MOVES);
    if (n <= 0) return false;

    sort_moves(state, moves, n);

    int best_val = -50000;
    int best_idx = 0;
    int alpha = -50000;
    int beta = 50000;

    for (int i = 0; i < n; i++) {
        ChessBoardState next = *state;
        chess_apply_move_state(&next, &moves[i], NULL);
        int val = -negamax(&next, depth - 1, 1, -beta, -alpha);
        if (val > best_val) {
            best_val = val;
            best_idx = i;
        }
        if (val > alpha) alpha = val;
    }

    *out_move = moves[best_idx];
    return true;
}
