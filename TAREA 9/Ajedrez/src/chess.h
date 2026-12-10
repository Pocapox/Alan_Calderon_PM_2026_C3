#ifndef CHESS_ENGINE_H
#define CHESS_ENGINE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CHESS_MAX_MOVES 256
#define CHESS_MAX_HISTORY 512

typedef enum {
    PIECE_NONE = 0,
    PIECE_PAWN = 1,
    PIECE_KNIGHT = 2,
    PIECE_BISHOP = 3,
    PIECE_ROOK = 4,
    PIECE_QUEEN = 5,
    PIECE_KING = 6
} PieceType;

typedef enum {
    COLOR_NONE = 0,
    COLOR_WHITE = 1,
    COLOR_BLACK = 2
} PieceColor;

enum {
    CASTLE_WK = 1 << 0,
    CASTLE_WQ = 1 << 1,
    CASTLE_BK = 1 << 2,
    CASTLE_BQ = 1 << 3
};

typedef enum {
    CHESS_STATUS_PLAYING = 0,
    CHESS_STATUS_CHECK = 1,
    CHESS_STATUS_CHECKMATE = 2,
    CHESS_STATUS_STALEMATE = 3,
    CHESS_STATUS_DRAW_50 = 4,
    CHESS_STATUS_DRAW_MATERIAL = 5
} ChessStatus;

typedef enum {
    CHESS_MODE_2P = 0,
    CHESS_MODE_1P_AI = 1
} ChessMode;

typedef struct {
    uint8_t type;  /* PieceType */
    uint8_t color; /* PieceColor */
} ChessPiece;

typedef struct {
    int8_t from_row;
    int8_t from_col;
    int8_t to_row;
    int8_t to_col;
    uint8_t promo; /* PieceType si promocion, si no PIECE_NONE */
    uint8_t flags; /* bit 0: captura, bit 1: en passant, bit 2: enroque */
} ChessMove;

enum {
    MOVE_FLAG_CAPTURE = 1 << 0,
    MOVE_FLAG_EP = 1 << 1,
    MOVE_FLAG_CASTLE = 1 << 2
};

typedef struct {
    ChessPiece board[8][8];
    uint8_t turn;          /* COLOR_WHITE o COLOR_BLACK */
    uint8_t castling;      /* máscara CASTLE_* */
    int8_t ep_row;         /* -1 si no hay captura al paso */
    int8_t ep_col;
    int halfmove_clock;
    int fullmove_number;
    bool has_last_move;
    ChessMove last_move;
} ChessBoardState;

typedef struct {
    ChessBoardState prev_state;
    ChessMove move;
    ChessPiece captured_piece;
    char notation[16];
} ChessHistoryEntry;

typedef struct {
    ChessBoardState state;
    ChessStatus status;
    ChessMode mode;
    int ai_depth;
    int history_count;
    ChessHistoryEntry history[CHESS_MAX_HISTORY];
} ChessGame;

PieceColor chess_opponent(PieceColor c);
void chess_init(ChessGame *game, ChessMode mode, int ai_depth);
void chess_state_init(ChessBoardState *s);

bool chess_is_square_attacked(const ChessBoardState *s, int row, int col, PieceColor by_color);
bool chess_is_in_check(const ChessBoardState *s, PieceColor color);

int chess_generate_legal_moves(const ChessBoardState *s, ChessMove *out_moves, int max_moves);
int chess_legal_moves_from(const ChessBoardState *s, int row, int col, ChessMove *out_moves, int max_moves);
bool chess_is_promotion_move(const ChessBoardState *s, int fr, int fc, int tr, int tc);

bool chess_apply_move_state(ChessBoardState *s, const ChessMove *m, ChessPiece *out_captured);
bool chess_make_move(ChessGame *game, const ChessMove *m);
bool chess_make_move_coords(ChessGame *game, int fr, int fc, int tr, int tc, PieceType promo);
bool chess_undo_move(ChessGame *game);

ChessStatus chess_evaluate_status(const ChessBoardState *s);
void chess_update_status(ChessGame *game);
char chess_piece_ascii(ChessPiece p);
const char *chess_piece_unicode(ChessPiece p);
void chess_format_move_notation(const ChessBoardState *before, const ChessBoardState *after,
                                const ChessMove *m, ChessStatus after_status, char *buf, int buf_sz);

#ifdef __cplusplus
}
#endif

#endif /* CHESS_ENGINE_H */
