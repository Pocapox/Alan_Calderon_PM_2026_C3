#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/ai.h"
#include "../src/chess.h"

static void clear_board(ChessBoardState *s, PieceColor turn) {
    memset(s, 0, sizeof(*s));
    s->turn = (uint8_t)turn;
    s->ep_row = -1;
    s->ep_col = -1;
    s->fullmove_number = 1;
}

static void place(ChessBoardState *s, int r, int c, PieceType t, PieceColor col) {
    s->board[r][c].type = (uint8_t)t;
    s->board[r][c].color = (uint8_t)col;
}

static void test_initial_moves_count(void) {
    ChessGame g;
    chess_init(&g, CHESS_MODE_2P, 3);
    ChessMove moves[CHESS_MAX_MOVES];
    int n = chess_generate_legal_moves(&g.state, moves, CHESS_MAX_MOVES);
    /* 16 movimientos de peón + 4 de caballo = 20 */
    assert(n == 20);
}

static void test_scholars_mate_and_undo(void) {
    ChessGame g;
    chess_init(&g, CHESS_MODE_2P, 3);

    /* 1. e4 e5 2. Bc4 Nc6 3. Qh5 Nf6 4. Qxf7# */
    assert(chess_make_move_coords(&g, 6, 4, 4, 4, PIECE_NONE)); /* e2-e4 */
    assert(chess_make_move_coords(&g, 1, 4, 3, 4, PIECE_NONE)); /* e7-e5 */
    assert(chess_make_move_coords(&g, 7, 5, 4, 2, PIECE_NONE)); /* Bf1-c4 */
    assert(chess_make_move_coords(&g, 0, 1, 2, 2, PIECE_NONE)); /* Nb8-c6 */
    assert(chess_make_move_coords(&g, 7, 3, 3, 7, PIECE_NONE)); /* Qd1-h5 */
    assert(chess_make_move_coords(&g, 0, 6, 2, 5, PIECE_NONE)); /* Ng8-f6 */
    assert(chess_make_move_coords(&g, 3, 7, 1, 5, PIECE_NONE)); /* Qh5xf7# */

    assert(g.status == CHESS_STATUS_CHECKMATE);
    assert(g.history_count == 7);

    assert(chess_undo_move(&g));
    assert(g.status == CHESS_STATUS_PLAYING);
    assert(g.state.turn == COLOR_WHITE);
    assert(g.history_count == 6);
}

static void test_pin_prevents_illegal_move(void) {
    ChessGame g;
    chess_init(&g, CHESS_MODE_2P, 3);
    clear_board(&g.state, COLOR_WHITE);
    place(&g.state, 7, 4, PIECE_KING, COLOR_WHITE);  /* e1 */
    place(&g.state, 6, 4, PIECE_ROOK, COLOR_WHITE);  /* e2 clavada */
    place(&g.state, 0, 4, PIECE_ROOK, COLOR_BLACK);  /* e8 */
    place(&g.state, 0, 0, PIECE_KING, COLOR_BLACK);  /* a8 */

    /* Torre blanca e2 no puede salir de la columna e */
    assert(!chess_make_move_coords(&g, 6, 4, 6, 5, PIECE_NONE));
    /* Pero sí puede moverse por la columna e */
    assert(chess_make_move_coords(&g, 6, 4, 3, 4, PIECE_NONE));
}

static void test_castling_and_attack_blocking(void) {
    ChessGame g;
    chess_init(&g, CHESS_MODE_2P, 3);
    clear_board(&g.state, COLOR_WHITE);
    place(&g.state, 7, 4, PIECE_KING, COLOR_WHITE);
    place(&g.state, 7, 7, PIECE_ROOK, COLOR_WHITE);
    place(&g.state, 7, 0, PIECE_ROOK, COLOR_WHITE);
    place(&g.state, 0, 4, PIECE_KING, COLOR_BLACK);
    g.state.castling = CASTLE_WK | CASTLE_WQ;

    /* Enroque corto legal */
    ChessGame g2 = g;
    assert(chess_make_move_coords(&g2, 7, 4, 7, 6, PIECE_NONE));
    assert(g2.state.board[7][6].type == PIECE_KING);
    assert(g2.state.board[7][5].type == PIECE_ROOK);

    /* Bloqueado si f1 está atacada */
    place(&g.state, 2, 5, PIECE_ROOK, COLOR_BLACK); /* f6 ataca f1 */
    assert(!chess_make_move_coords(&g, 7, 4, 7, 6, PIECE_NONE));
    /* Enroque largo sigue siendo legal */
    assert(chess_make_move_coords(&g, 7, 4, 7, 2, PIECE_NONE));
    assert(g.state.board[7][2].type == PIECE_KING);
    assert(g.state.board[7][3].type == PIECE_ROOK);
}

static void test_en_passant_and_promotion(void) {
    ChessGame g;
    chess_init(&g, CHESS_MODE_2P, 3);
    assert(chess_make_move_coords(&g, 6, 4, 4, 4, PIECE_NONE)); /* e2-e4 */
    assert(chess_make_move_coords(&g, 1, 0, 2, 0, PIECE_NONE)); /* a7-a6 */
    assert(chess_make_move_coords(&g, 4, 4, 3, 4, PIECE_NONE)); /* e4-e5 */
    assert(chess_make_move_coords(&g, 1, 3, 3, 3, PIECE_NONE)); /* d7-d5 */
    /* Captura al paso e5xd6 */
    assert(chess_make_move_coords(&g, 3, 4, 2, 3, PIECE_NONE));
    assert(g.state.board[2][3].type == PIECE_PAWN && g.state.board[2][3].color == COLOR_WHITE);
    assert(g.state.board[3][3].type == PIECE_NONE);

    /* Promoción a caballo */
    ChessGame gp;
    chess_init(&gp, CHESS_MODE_2P, 3);
    clear_board(&gp.state, COLOR_WHITE);
    place(&gp.state, 7, 4, PIECE_KING, COLOR_WHITE);
    place(&gp.state, 0, 7, PIECE_KING, COLOR_BLACK);
    place(&gp.state, 1, 0, PIECE_PAWN, COLOR_WHITE);
    assert(chess_is_promotion_move(&gp.state, 1, 0, 0, 0));
    assert(chess_make_move_coords(&gp, 1, 0, 0, 0, PIECE_KNIGHT));
    assert(gp.state.board[0][0].type == PIECE_KNIGHT);
}

static void test_stalemate_and_ai(void) {
    ChessGame g;
    chess_init(&g, CHESS_MODE_2P, 3);
    clear_board(&g.state, COLOR_BLACK);
    place(&g.state, 0, 7, PIECE_KING, COLOR_BLACK);  /* h8 */
    place(&g.state, 2, 6, PIECE_QUEEN, COLOR_WHITE); /* g6 */
    place(&g.state, 2, 5, PIECE_KING, COLOR_WHITE);  /* f6 */
    chess_update_status(&g);
    assert(g.status == CHESS_STATUS_STALEMATE);

    /* AI elige una jugada legal y encuentra mate en 1 */
    ChessGame gai;
    chess_init(&gai, CHESS_MODE_1P_AI, 2);
    clear_board(&gai.state, COLOR_BLACK);
    place(&gai.state, 7, 7, PIECE_KING, COLOR_WHITE);  /* h1 */
    place(&gai.state, 6, 6, PIECE_PAWN, COLOR_WHITE);  /* g2 */
    place(&gai.state, 6, 7, PIECE_PAWN, COLOR_WHITE);  /* h2 */
    place(&gai.state, 0, 4, PIECE_KING, COLOR_BLACK);  /* e8 */
    place(&gai.state, 2, 0, PIECE_ROOK, COLOR_BLACK);  /* a6 */

    ChessMove ai_m;
    assert(chess_ai_choose_move(&gai.state, 2, &ai_m));
    assert(chess_make_move(&gai, &ai_m));
    /* Ra6-a1# es mate en 1 */
    assert(gai.status == CHESS_STATUS_CHECKMATE);
}

int main(void) {
    test_initial_moves_count();
    test_scholars_mate_and_undo();
    test_pin_prevents_illegal_move();
    test_castling_and_attack_blocking();
    test_en_passant_and_promotion();
    test_stalemate_and_ai();
    printf("Todos los tests de Ajedrez pasaron correctamente.\n");
    return 0;
}
